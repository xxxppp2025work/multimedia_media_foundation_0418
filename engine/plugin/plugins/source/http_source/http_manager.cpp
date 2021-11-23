/*
 * Copyright (c) 2021-2021 Huawei Device Co., Ltd.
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
 
#include "http_manager.h"
#include <algorithm>
#include <securec.h>
#include "foundation/log.h"
#include "osal/utils/util.h"

namespace OHOS {
namespace Media {
namespace Plugin {
constexpr int SEGMENT_BUFFER_SIZE = 48 * 1024;
constexpr int ERROR_CODE_COULDNT_RESOLVE_HOST = 6;
constexpr int ERROR_MAX_RETRY_TIMES = 2;

void ReceiveData(unsigned char *data, int len, void *priv)
{
    if (priv == nullptr || data == nullptr || len < 0) {
        return;
    }
    auto httpManager = reinterpret_cast<HttpManager *>(priv);
    if (httpManager->bufferHandle_ == nullptr) {
        return;
    }
    bool ret = false;
    do {
        if (httpManager->GetHttpStatus() != HTTP_STATUS_PLAY) {
            return;
        }
        if (httpManager->retryTimes_ > 0 && len >= SEGMENT_BUFFER_SIZE) {
            httpManager->retryTimes_ = 0;
        }
        ret = httpManager->bufferHandle_->RingbufferWrite(data, len);
        if (!ret) {
            OHOS::Media::OSAL::SleepFor(100);
        }
    } while (!ret);
    return;
}

void OnFinished(void *priv)
{
    if (priv == nullptr) {
        return;
    }
    auto httpManager = reinterpret_cast<HttpManager *>(priv);
    if (httpManager->bufferHandle_ == nullptr) {
        return;
    }
    if (httpManager->GetHttpStatus() != HTTP_STATUS_PLAY) {
        return;
    }
    httpManager->bufferHandle_->SetControlCommend(BUFFER_CTL_TYPE_NO_MORE_DATA, nullptr, 0, nullptr, 0);
    httpManager->status_ = HTTP_STATUS_END;
}

void OnFailed(int httpError, int localError, void *priv, int supportRetry)
{
    if (priv == nullptr) {
        return;
    }
    MEDIA_LOG_E("http %d LocalError %d", httpError, localError);
    auto httpManager = reinterpret_cast<HttpManager *>(priv);
    if (httpManager->GetHttpStatus() == HTTP_STATUS_PAUSE) {
        MEDIA_LOG_E("Current status is pause");
        return;
    }
    if (httpManager->IsNeedRetry(localError, supportRetry)) {
        return;
    }
    if (httpManager->httpAttr_.pluginHandle != nullptr && httpManager->httpAttr_.callbackFunc != nullptr) {
        httpManager->httpAttr_.callbackFunc(httpError, localError, httpManager->httpAttr_.pluginHandle, 0);
    }
}

HttpManager::HttpManager() noexcept {}
HttpManager::~HttpManager() {}

bool HttpManager::IsNeedRetry(int localError, int supportRetry)
{
    if (supportRetry == 0 || localError == -1) {
        return false;
    }
    if (localError == ERROR_CODE_COULDNT_RESOLVE_HOST) {
        return false;
    }
    if (retryTimes_ < ERROR_MAX_RETRY_TIMES && !isRetry_) {
        isRetry_ = true;
        retryTimes_++;
        return true;
    }
    return false;
}

UrlType HttpManager::IsHlsSource(std::string &url)
{
    if (url.empty() || url.find("http") == 0) {
        return URL_UNKNOWN;
    }
    if (url.substr(url.length() - 5, url.length()) == ".m3u8") {
        return URL_HLS;
    } else {
        return URL_HTTP;
    }
}

bool HttpManager::HttpOpen(std::string &url, HttpAttr &attr)
{
    if (url.empty()) {
        return false;
    }
    bufferHandle_ = std::make_shared<WaterlineBuffer>();
    if (IsHlsSource(url) == URL_HTTP) {
        sourceHandle_ = std::make_shared<SegmentSource>();
    } else {
        // todo
    }
    if (bufferHandle_ == nullptr || sourceHandle_ == nullptr) {
        return false;
    }
    httpAttr_ = attr;
    httpAttr_.bufferSize = attr.bufferSize > 0 ? attr.bufferSize : DEFAULT_SOURCE_SIZE;
    httpAttr_.priority = attr.priority > 0 ? attr.priority : DEFAULT_PRIORITY;
    sourceBuffer_ = bufferHandle_->RingbufferOpen(httpAttr_.bufferSize);
    sourceHandle_->SourceSetOnData(ReceiveData, this);
    sourceHandle_->SourceSetOnEnd(OnFinished, this);
    sourceHandle_->SourceSetOnError(OnFailed, this);
    sourceHandle_->SourceSetCertFile(httpAttr_.certFile);
    sourceHandle_->SourceSetPriority(httpAttr_.priority);
    if (!sourceHandle_->SourceOpen(url)) {
        MEDIA_LOG_E("SourceOpen failed");
		HttpClose();
        return false;
    }
    /*todo: monitor handle*/
    status_ = HTTP_STATUS_PLAY;
    return true;
}

void HttpManager::HttpClose()
{
    status_ = HTTP_STATUS_STOP;
    httpAttr_.callbackFunc = nullptr;
    httpAttr_.pluginHandle = nullptr;
    httpAttr_.certFile = "";
    /*todo: monitor handle*/
    if (sourceHandle_ != nullptr) {
        sourceHandle_->SourceClose();
        sourceHandle_.reset();
        sourceHandle_ = nullptr;
    }
    if (sourceBuffer_ != nullptr) {
        bufferHandle_.RingbufferClose();
        bufferHandle_.reset();
        bufferHandle_ = nullptr;
        sourceBuffer_ = nullptr;
    }
}

bool HttpManager::HttpRead(unsigned char *buff, unsigned int wantReadLength, unsigned int &realReadLength, int &flag)
{
    if (bufferHandle_ == nullptr || sourceHandle_ == nullptr) {
        return false;
    }
    lastReadTime_ = 0;
    if (status_ == HTTP_STATUS_SEEK) {
        return true;
    } else if (status_ == HTTP_STATUS_PAUSE) {
        if (IsStreaming()) {
            MEDIA_LOG_I("Info: PAUSE=>PLAY streaming");
            bufferHandle_->RingbufferReset();
            sourceHandle_->SourceSeek(0);
        } else {
            unsigned int position = bufferHandle_->GetWritePosition();
            sourceHandle_->SourceSeek(position);
        }
        status_ = HTTP_STATUS_PLAY;
    }
    bool ret = bufferHandle_->RingbufferRead(buff, wantReadLength, realReadLength);
    if (status_ == HTTP_STATUS_END && realReadLength == 0) {
        flag = 1;
    }
    return ret;
}

bool HttpManager::HttpPeek(unsigned char *buff, unsigned int wantReadLength, unsigned int &realReadLength)
{
    if (bufferHandle_ == nullptr) {
        return false;
    }
    return bufferHandle_->RingbufferPeek(buff, wantReadLength, realReadLength);
}

bool HttpManager::HttpSeek(int offset)
{
    if (bufferHandle_ == nullptr || sourceHandle_ == nullptr) {
        return false;
    }
    if (status_ == HTTP_STATUS_SEEK) {
        MEDIA_LOG_W("http seek");
        return true;
    }
    status_ = HTTP_STATUS_SEEK;
    lastReadTime_ = 0;
    if (isRetry_ == 0) {
        if (bufferHandle_->RingBufferSeek(offset)) {
            status_ = HTTP_STATUS_PLAY;
            return true;
        }
    } else {
        MEDIA_LOG_W("Retry for error");
    }
    if (sourceHandle_->SourceSeek(offset)) {
        bufferHandle_->RingbufferReset();
        bufferHandle_->SetWritePosition(offset);
        status_ = HTTP_STATUS_PLAY;
        return true;
    }
    return false;
}

bool HttpManager::HttpPause()
{
    if (sourceHandle_ == nullptr) {
        return false;
    }
    sourceHandle_->SourceStop();
    status_ = HTTP_STATUS_PAUSE;
    return true;
}

bool HttpManager::HttpReset()
{
    if (bufferHandle_ == nullptr || sourceHandle_ == nullptr) {
        return false;
    }
    status_ = HTTP_STATUS_SEEK;
    unsigned int position = bufferHandle_->GetWritePosition();
    if (sourceHandle_->SourceSeek(position)) {
        status_ = HTTP_STATUS_PLAY;
        return true;
    }
    return false;
}

unsigned int HttpManager::GetContentLength() const
{
    if (sourceHandle_ == nullptr) {
        return 0;
    }
    unsigned int length = 0;
    if (!sourceHandle_->SourceControl(SOURCE_CTL_TYPE_GET_CONTENT_LENGTH, nullptr, 0, &length, sizeof(length))) {
        MEDAI_LOG_W("GetContentLength failed");
    }
    return length;
}

HttpStatus HttpManager::GetHttpStatus() const
{
    return status_;
}

unsigned int HttpManager::GetLastReadTime() const
{
    return lastReadTime_;
}

void HttpManager::GetHttpBufferRange(unsigned int &read, unsigned int &write)
{
    if (bufferHandle_ == nullptr) {
        read = 0;
        write = 0;
        return;
    }
    read = bufferHandle_->GetReadPosition();
    write = bufferHandle_->GetWritePosition();
    return;
}

void HttpManager::SetWaterline(int high, int low)
{
    if (bufferHandle_ == nullptr) {
        return;
    }
    if (bufferHandle_->SetControlCommend(BUFFER_CTL_MODIFY_WATERLINE_H, &high, sizeof(high), nullptr, 0) == -1) {
        MEDIA_LOG_E("SetWaterline failed");
    }
    return;
}

bool HttpManager::IsStreaming()
{
    if (sourceHandle_ == nullptr) {
        return false;
    }
    bool ret = false;
    sourceHandle_->SourceControl(SOURCE_CTL_TYPE_IS_STREAMING, nullptr, 0, &ret, sizeof(ret));
    return ret;
}

}
}
}