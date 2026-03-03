/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define HST_LOG_TAG "HttpCurlClient"

#include "http_curl_client.h"
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#endif
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <regex>
#include "foundation/log.h"
#include <foundation/osal/thread/scoped_lock.h>
#include "foundation/utils/hitrace_utils.h"
#include "securec.h"

#ifndef CA_DIR
#define CA_DIR "/etc/ssl/certs/"
#endif

namespace OHOS {
namespace Media {
namespace Plugin {
namespace HttpPlugin {
namespace {
constexpr long CONNECT_TIMEOUT_SECONDS = 5;
constexpr long SSL_VERIFY_PEER_ENABLED = 1L;
constexpr long SSL_VERIFY_HOST_ENABLED = 2L;
constexpr long ENABLE_HTTP_REDIRECT = 1L;
constexpr long MAX_REDIRECT_COUNT = 5L;
constexpr long LOW_SPEED_LIMIT_KB = 2;
constexpr long LOW_SPEED_TIME_SECONDS = 5;
constexpr long TCP_KEEPALIVE_ENABLED = 1L;
constexpr long TCP_KEEP_INTERVAL_SECONDS = 5L;
constexpr uint32_t IPV4_FIRST_OCTET_SHIFT = 24;
constexpr uint32_t IPV4_SECOND_OCTET_SHIFT = 16;
constexpr uint8_t IPV4_CURRENT_NETWORK_FIRST = 0;
constexpr uint8_t IPV4_PRIVATE_CLASS_A_FIRST = 10;
constexpr uint8_t IPV4_LOOPBACK_FIRST = 127;
constexpr uint8_t IPV4_SHARED_ADDRESS_FIRST = 100;
constexpr uint8_t IPV4_SHARED_ADDRESS_SECOND_MIN = 64;
constexpr uint8_t IPV4_SHARED_ADDRESS_SECOND_MAX = 127;
constexpr uint8_t IPV4_LINK_LOCAL_FIRST = 169;
constexpr uint8_t IPV4_LINK_LOCAL_SECOND = 254;
constexpr uint8_t IPV4_PRIVATE_CLASS_B_FIRST = 172;
constexpr uint8_t IPV4_PRIVATE_CLASS_B_SECOND_MIN = 16;
constexpr uint8_t IPV4_PRIVATE_CLASS_B_SECOND_MAX = 31;
constexpr uint8_t IPV4_PRIVATE_CLASS_C_FIRST = 192;
constexpr uint8_t IPV4_PRIVATE_CLASS_C_SECOND = 168;
constexpr uint8_t IPV4_MULTICAST_FIRST = 224;
constexpr size_t IPV6_ADDRESS_BYTE_COUNT = 16;
constexpr size_t IPV6_LOOPBACK_PREFIX_BYTE_COUNT = IPV6_ADDRESS_BYTE_COUNT - 1;
constexpr uint8_t IPV6_LOOPBACK_LAST_BYTE = 1;
constexpr uint8_t IPV6_LINK_LOCAL_PREFIX_FIRST = 0xFE;
constexpr uint8_t IPV6_LINK_LOCAL_PREFIX_MASK = 0xC0;
constexpr uint8_t IPV6_LINK_LOCAL_PREFIX_VALUE = 0x80;
constexpr uint8_t IPV6_UNIQUE_LOCAL_PREFIX_MASK = 0xFE;
constexpr uint8_t IPV6_UNIQUE_LOCAL_PREFIX_VALUE = 0xFC;
constexpr char LOCALHOST_NAME[] = "localhost";
constexpr char METADATA_HOST_PREFIX[] = "metadata.";
constexpr size_t METADATA_HOST_PREFIX_LEN = sizeof(METADATA_HOST_PREFIX) - 1;
constexpr char INTERNAL_DOMAIN_SUFFIX[] = ".internal";
constexpr size_t INTERNAL_DOMAIN_SUFFIX_LEN = sizeof(INTERNAL_DOMAIN_SUFFIX) - 1;

std::string ToLower(const std::string& value)
{
    std::string result = value;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return result;
}

bool ParseUrlHost(const std::string& url, std::string& scheme, std::string& host)
{
    auto schemePos = url.find("://");
    if (schemePos == std::string::npos || schemePos == 0) {
        return false;
    }
    scheme = ToLower(url.substr(0, schemePos));

    size_t authorityStart = schemePos + 3;
    if (authorityStart >= url.size()) {
        return false;
    }
    size_t authorityEnd = url.find_first_of("/?#", authorityStart);
    std::string authority = (authorityEnd == std::string::npos) ? url.substr(authorityStart) :
        url.substr(authorityStart, authorityEnd - authorityStart);
    if (authority.empty()) {
        return false;
    }

    size_t atPos = authority.rfind('@');
    std::string hostPort = (atPos == std::string::npos) ? authority : authority.substr(atPos + 1);
    if (hostPort.empty()) {
        return false;
    }

    if (hostPort.front() == '[') {
        size_t endBracketPos = hostPort.find(']');
        if (endBracketPos == std::string::npos || endBracketPos <= 1) {
            return false;
        }
        host = hostPort.substr(1, endBracketPos - 1);
        if (endBracketPos + 1 < hostPort.size() && hostPort[endBracketPos + 1] != ':') {
            return false;
        }
    } else {
        size_t colonPos = hostPort.rfind(':');
        if (colonPos != std::string::npos && hostPort.find(':') == colonPos) {
            host = hostPort.substr(0, colonPos);
        } else {
            host = hostPort;
        }
    }
    host = ToLower(host);
    return !host.empty();
}

bool IsBlockedIpv4(uint32_t addressInHostOrder)
{
    uint8_t first = static_cast<uint8_t>((addressInHostOrder >> IPV4_FIRST_OCTET_SHIFT) & 0xFF);
    uint8_t second = static_cast<uint8_t>((addressInHostOrder >> IPV4_SECOND_OCTET_SHIFT) & 0xFF);
    if (first == IPV4_CURRENT_NETWORK_FIRST || first == IPV4_PRIVATE_CLASS_A_FIRST || first == IPV4_LOOPBACK_FIRST) {
        return true;
    }
    if (first == IPV4_SHARED_ADDRESS_FIRST &&
        second >= IPV4_SHARED_ADDRESS_SECOND_MIN && second <= IPV4_SHARED_ADDRESS_SECOND_MAX) {
        return true;
    }
    if (first == IPV4_LINK_LOCAL_FIRST && second == IPV4_LINK_LOCAL_SECOND) {
        return true;
    }
    if (first == IPV4_PRIVATE_CLASS_B_FIRST &&
        second >= IPV4_PRIVATE_CLASS_B_SECOND_MIN && second <= IPV4_PRIVATE_CLASS_B_SECOND_MAX) {
        return true;
    }
    if (first == IPV4_PRIVATE_CLASS_C_FIRST && second == IPV4_PRIVATE_CLASS_C_SECOND) {
        return true;
    }
    if (first >= IPV4_MULTICAST_FIRST) {
        return true;
    }
    return false;
}

bool IsBlockedIpv6(const in6_addr& address)
{
    const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&address);
    bool allZero = true;
    for (size_t i = 0; i < IPV6_ADDRESS_BYTE_COUNT; ++i) {
        if (bytes[i] != 0) {
            allZero = false;
            break;
        }
    }
    if (allZero) {
        return true;
    }

    bool isLoopback = true;
    for (size_t i = 0; i < IPV6_LOOPBACK_PREFIX_BYTE_COUNT; ++i) {
        if (bytes[i] != 0) {
            isLoopback = false;
            break;
        }
    }
    if (isLoopback && bytes[IPV6_LOOPBACK_PREFIX_BYTE_COUNT] == IPV6_LOOPBACK_LAST_BYTE) {
        return true;
    }

    if (bytes[0] == IPV6_LINK_LOCAL_PREFIX_FIRST &&
        (bytes[1] & IPV6_LINK_LOCAL_PREFIX_MASK) == IPV6_LINK_LOCAL_PREFIX_VALUE) {
        return true;
    }
    if ((bytes[0] & IPV6_UNIQUE_LOCAL_PREFIX_MASK) == IPV6_UNIQUE_LOCAL_PREFIX_VALUE) {
        return true;
    }
    return false;
}

bool IsMetadataInternalHost(const std::string& host)
{
    if (host.size() <= METADATA_HOST_PREFIX_LEN + INTERNAL_DOMAIN_SUFFIX_LEN) {
        return false;
    }
    bool hasMetadataPrefix = host.compare(0, METADATA_HOST_PREFIX_LEN, METADATA_HOST_PREFIX) == 0;
    bool hasInternalSuffix = host.compare(host.size() - INTERNAL_DOMAIN_SUFFIX_LEN, INTERNAL_DOMAIN_SUFFIX_LEN,
                                          INTERNAL_DOMAIN_SUFFIX) == 0;
    return hasMetadataPrefix && hasInternalSuffix;
}

bool IsBlockedHost(const std::string& host)
{
    if (host == LOCALHOST_NAME || IsMetadataInternalHost(host)) {
        return true;
    }
    in_addr ipv4Address {};
    if (inet_pton(AF_INET, host.c_str(), &ipv4Address) == 1) {
        return IsBlockedIpv4(ntohl(ipv4Address.s_addr));
    }

    in6_addr ipv6Address {};
    if (inet_pton(AF_INET6, host.c_str(), &ipv6Address) == 1) {
        return IsBlockedIpv6(ipv6Address);
    }
    return false;
}
}

HttpCurlClient::HttpCurlClient(RxHeader headCallback, RxBody bodyCallback, void *userParam)
    : rxHeader_(headCallback), rxBody_(bodyCallback), userParam_(userParam)
{
    MEDIA_LOG_I("HttpCurlClient ctor");
}

HttpCurlClient::~HttpCurlClient()
{
    MEDIA_LOG_I("~HttpCurlClient dtor");
}

bool HttpCurlClient::IsUrlSafe(const std::string& url)
{
    std::string scheme;
    std::string host;
    if (!ParseUrlHost(url, scheme, host)) {
        MEDIA_LOG_E("URL parsing failed.");
        return false;
    }
    if (scheme != "http" && scheme != "https") {
        MEDIA_LOG_E("Unsupported URL scheme.");
        return false;
    }
    if (IsBlockedHost(host)) {
        MEDIA_LOG_E("URL host is not allowed.");
        return false;
    }
    return true;
}

Status HttpCurlClient::Init()
{
    FALSE_LOG(curl_global_init(CURL_GLOBAL_ALL) == CURLE_OK);
    return Status::OK;
}

Status HttpCurlClient::Open(const std::string& url)
{
    if (easyHandle_ != nullptr) {
        curl_easy_cleanup(easyHandle_);
        easyHandle_ = nullptr;
    }

    std::string parsedUrl = UrlParse(url);
    if (!IsUrlSafe(parsedUrl)) {
        MEDIA_LOG_E("Open failed, URL check failed.");
        return Status::ERROR_INVALID_PARAMETER;
    }
    easyHandle_ = curl_easy_init();
    FALSE_RETURN_V(easyHandle_ != nullptr, Status::ERROR_NULL_POINTER);
    InitCurlEnvironment(parsedUrl);
    return Status::OK;
}

Status HttpCurlClient::Close()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_I("Close client");
    curl_easy_setopt(easyHandle_, CURLOPT_TIMEOUT, 1);
    if (easyHandle_) {
        curl_easy_cleanup(easyHandle_);
        easyHandle_ = nullptr;
    }
    return Status::OK;
}

Status HttpCurlClient::Deinit()
{
    if (easyHandle_) {
        curl_easy_cleanup(easyHandle_);
        easyHandle_ = nullptr;
    }
    curl_global_cleanup();
    return Status::OK;
}

void HttpCurlClient::InitCurlEnvironment(const std::string& url)
{
    curl_easy_setopt(easyHandle_, CURLOPT_URL, url.c_str());
    curl_easy_setopt(easyHandle_, CURLOPT_CONNECTTIMEOUT, CONNECT_TIMEOUT_SECONDS);

    curl_easy_setopt(easyHandle_, CURLOPT_SSL_VERIFYPEER, SSL_VERIFY_PEER_ENABLED);
    curl_easy_setopt(easyHandle_, CURLOPT_SSL_VERIFYHOST, SSL_VERIFY_HOST_ENABLED);
    curl_easy_setopt(easyHandle_, CURLOPT_CAINFO, CA_DIR "cacert.pem");

    curl_easy_setopt(easyHandle_, CURLOPT_HTTPGET, 1L);

    curl_easy_setopt(easyHandle_, CURLOPT_FORBID_REUSE, 0L);
    curl_easy_setopt(easyHandle_, CURLOPT_FOLLOWLOCATION, ENABLE_HTTP_REDIRECT);
    curl_easy_setopt(easyHandle_, CURLOPT_MAXREDIRS, MAX_REDIRECT_COUNT);
#ifdef CURLOPT_PROTOCOLS
    curl_easy_setopt(easyHandle_, CURLOPT_PROTOCOLS, CURLPROTO_HTTP | CURLPROTO_HTTPS);
#endif
#ifdef CURLOPT_REDIR_PROTOCOLS
    curl_easy_setopt(easyHandle_, CURLOPT_REDIR_PROTOCOLS, CURLPROTO_HTTP | CURLPROTO_HTTPS);
#endif

    curl_easy_setopt(easyHandle_, CURLOPT_WRITEFUNCTION, rxBody_);
    curl_easy_setopt(easyHandle_, CURLOPT_WRITEDATA, userParam_);
    curl_easy_setopt(easyHandle_, CURLOPT_HEADERFUNCTION, rxHeader_);
    curl_easy_setopt(easyHandle_, CURLOPT_HEADERDATA, userParam_);

    curl_easy_setopt(easyHandle_, CURLOPT_LOW_SPEED_LIMIT, LOW_SPEED_LIMIT_KB);
    // 连续5s下载速度低于2kb/s会触发timeout
    curl_easy_setopt(easyHandle_, CURLOPT_LOW_SPEED_TIME, LOW_SPEED_TIME_SECONDS);

    curl_easy_setopt(easyHandle_, CURLOPT_TCP_KEEPALIVE, TCP_KEEPALIVE_ENABLED);
    curl_easy_setopt(easyHandle_, CURLOPT_TCP_KEEPINTVL, TCP_KEEP_INTERVAL_SECONDS);
}

std::string HttpCurlClient::UrlParse(const std::string& url)
{
    std::string s;
    std::regex_replace(std::back_inserter(s), url.begin(), url.end(), std::regex(" "), "%20");
    return s;
}

// RequestData run in HttpDownload thread,
// Open, Close, Deinit run in other thread.
// Should call Open before start HttpDownload thread.
// Should Pause HttpDownload thread then Close, Deinit.
Status HttpCurlClient::RequestData(long startPos, int len, NetworkServerErrorCode& serverCode,
                                   NetworkClientErrorCode& clientCode)
{
    SYNC_TRACER();
    FALSE_RETURN_V(easyHandle_ != nullptr, Status::ERROR_NULL_POINTER);
    if (startPos >= 0) {
        char requestRange[128] = {0};
        if (len > 0) {
            snprintf_s(requestRange, sizeof(requestRange), sizeof(requestRange) - 1, "%ld-%ld",
                       startPos, startPos + len - 1);
        } else {
            snprintf_s(requestRange, sizeof(requestRange), sizeof(requestRange) - 1, "%ld-", startPos);
        }
        MEDIA_LOG_DD("RequestData: requestRange " PUBLIC_LOG_S, requestRange);
        curl_easy_setopt(easyHandle_, CURLOPT_RANGE, requestRange);
    }
    curl_slist *headers {nullptr};
    headers = curl_slist_append(headers, "Connection: Keep-alive");
    headers = curl_slist_append(headers, "Keep-Alive: timeout=120");
    curl_easy_setopt(easyHandle_, CURLOPT_HTTPHEADER, headers);
    
    MEDIA_LOG_D("RequestData: startPos " PUBLIC_LOG_D32 ", len " PUBLIC_LOG_D32, static_cast<int>(startPos), len);
    OSAL::ScopedLock lock(mutex_);
    FALSE_RETURN_V(easyHandle_ != nullptr, Status::ERROR_NULL_POINTER);
    CURLcode returnCode = curl_easy_perform(easyHandle_);
    if (headers != nullptr) {
        curl_slist_free_all(headers);
    }
    clientCode = NetworkClientErrorCode::ERROR_OK;
    serverCode = 0;
    if (returnCode != CURLE_OK) {
        MEDIA_LOG_E("Curl error " PUBLIC_LOG_D32, returnCode);
        if (returnCode == CURLE_WRITE_ERROR) {
            clientCode = NetworkClientErrorCode::ERROR_NOT_RETRY;
        } else if (returnCode == CURLE_COULDNT_CONNECT || returnCode == CURLE_OPERATION_TIMEDOUT) {
            clientCode = NetworkClientErrorCode::ERROR_TIME_OUT;
        } else {
            clientCode = NetworkClientErrorCode::ERROR_UNKNOWN;
        }
        return Status::ERROR_CLIENT;
    } else {
        int64_t httpCode = 0;
        curl_easy_getinfo(easyHandle_, CURLINFO_RESPONSE_CODE, &httpCode);
        if (httpCode >= 400) { // 400
            MEDIA_LOG_E("Http error " PUBLIC_LOG_D64, httpCode);
            serverCode = httpCode;
            return Status::ERROR_SERVER;
        }
    }
    return Status::OK;
}
}
}
}
}
