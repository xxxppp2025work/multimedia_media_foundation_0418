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

#define HST_LOG_TAG "FileFdSourcePlugin"

#include "file_fd_source_plugin.h"
#include <regex>
#include <sys/stat.h>
#include "foundation/log.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace FileFdSource {
namespace {
size_t GetFileSize(const int32_t& fd)
{
    size_t fileSize = 0;
    struct stat stat{};
    if(fstat(fd, &stat) == 0) {
        fileSize = static_cast<size_t>(stat.st_size);
        return fileSize;
    }
    return fileSize;
}
}
std::shared_ptr<SourcePlugin> FileFdSourcePluginCreator(const std::string& name)
{
    return std::make_shared<FileFdSourcePlugin>(name);
}

Status FileFdSourceRegister(const std::shared_ptr<Register>& reg)
{
    SourcePluginDef definition;
    definition.name = "FileFdSource";
    definition.description = "File Fd source";
    definition.rank = 100; // 100: max rank
    definition.protocol.emplace_back(ProtocolType::FD);
    definition.creator = FileFdSourcePluginCreator;
    return reg->AddPlugin(definition);
}

PLUGIN_DEFINITION(FileFdSource, LicenseType::APACHE_V2, FileFdSourceRegister, [] {});

FileFdSourcePlugin::FileFdSourcePlugin(std::string name)
        : SourcePlugin(std::move(name)), fileSize_(0), fp_(nullptr), isSeekable_(true), position_(0)
{
    MEDIA_LOG_D("IN");
}

FileFdSourcePlugin::~FileFdSourcePlugin()
{
    fp_ = nullptr;
    close(fd_);
}

Status FileFdSourcePlugin::SetCallback(Callback* cb)
{
    MEDIA_LOG_D("IN");
    return Status::ERROR_UNIMPLEMENTED;
}

Status FileFdSourcePlugin::SetSource(std::shared_ptr<MediaSource> source)
{
    MEDIA_LOG_D("IN");
    auto err = ParseUriInfo(source->GetSourceUri());
    if (err != Status::OK) {
        MEDIA_LOG_E("Parse file name from uri fail, uri: " PUBLIC_LOG_S , source->GetSourceUri().c_str());
    }
    fp_ = fdopen(fd_, "rb");
    fileSize_ = GetFileSize(fd_);
    return err;
}

Status FileFdSourcePlugin::Read(std::shared_ptr<Buffer>& buffer, size_t expectedLen)
{
    if (std::feof(fp_)) {
        MEDIA_LOG_W("It is the end of file!");
        return Status::END_OF_STREAM;
    }

    std::shared_ptr<Memory> bufData;

    // There is no buffer, so alloc it
    if(!buffer) {
        buffer = std::make_shared<Buffer>();
    }
    if (buffer->IsEmpty()) {
        bufData = buffer->AllocMemory(GetAllocator(), expectedLen);
    } else {
        bufData = buffer->GetMemory();
    }
    expectedLen = std::min(static_cast<size_t>(fileSize_ - position_), expectedLen);
    expectedLen = std::min(bufData->GetCapacity(), expectedLen);

    MEDIA_LOG_D("buffer position " PUBLIC_LOG_U64 ", expectedLen " PUBLIC_LOG_ZU, position_, expectedLen);
    auto size = std::fread(bufData->GetWritableAddr(expectedLen), sizeof(char), expectedLen, fp_);
    bufData->UpdateDataSize(size);
    position_ += bufData->GetSize();
    MEDIA_LOG_D("position_: " PUBLIC_LOG_U64 ", readSize: " PUBLIC_LOG_ZU ,
                position_, bufData->GetSize());
    return Status::OK;
}

Status FileFdSourcePlugin::GetSize(size_t& size)
{
    MEDIA_LOG_D("IN");
    if (fp_ == nullptr) {
        MEDIA_LOG_E("Need call SetSource() to open file first");
        return Status::ERROR_WRONG_STATE;
    }
    size = fileSize_;
    MEDIA_LOG_D("fileSize_: " PUBLIC_LOG_ZU , size);
    return Status::OK;
}

bool FileFdSourcePlugin::IsSeekable()
{
    MEDIA_LOG_D("IN");
    return isSeekable_;
}

Status FileFdSourcePlugin::SeekTo(uint64_t offset)
{
    if (!fp_ || (offset > fileSize_) || (position_ == offset)) {
        MEDIA_LOG_E("Invalid operation");
        return Status::ERROR_WRONG_STATE;
    }
    std::clearerr(fp_);
    if (std::fseek(fp_, static_cast<long int>(offset), SEEK_SET) != 0) {
        std::clearerr(fp_);
        (void)std::fseek(fp_, static_cast<long int>(position_), SEEK_SET);
        MEDIA_LOG_E("Seek to " PUBLIC_LOG_U64, offset);
        return Status::ERROR_UNKNOWN;
    }
    position_ = offset;
    if (std::feof(fp_)) {
        MEDIA_LOG_I("It is the end of file!");
    }
    MEDIA_LOG_D("seek to position_: " PUBLIC_LOG_U64 " success", position_);
    return Status::OK;
}

//uri format:fd://xxxx?offset=xxxx&size=xxx"
Status FileFdSourcePlugin::ParseUriInfo(const std::string& uri) {
    if (uri.empty()) {
        MEDIA_LOG_E("uri is empty");
        return Status::ERROR_INVALID_PARAMETER;
    }
    MEDIA_LOG_D("uri: " PUBLIC_LOG "s", uri.c_str());
    if (uri.find("fd://") != std::string::npos) {
        if (uri.find('#') != std::string::npos) {
            MEDIA_LOG_E("Invalid uri format: " PUBLIC_LOG_S , uri.c_str());
            return Status::ERROR_INVALID_PARAMETER;
        }
        auto pos = uri.find("fd:");
        if (pos == std::string::npos) {
            MEDIA_LOG_E("Invalid file uri format: " PUBLIC_LOG_S , uri.c_str());
            return Status::ERROR_INVALID_PARAMETER;
        }
        std::regex pattern("\\d+");
        std::string::const_iterator itStart = uri.begin();
        std::string::const_iterator itEnd = uri.end();
        std::smatch ret;
        std::vector<std::string> UriInfo;
        while(regex_search(itStart, itEnd, ret, pattern)) {
            UriInfo.push_back(ret[0]);
            itStart = ret[0].second;
        }
        auto fd = UriInfo[0];
        auto offset = UriInfo[1];
        auto size = UriInfo[2];
        fd_ = _atoi64(fd.c_str());
        offset_ = _atoi64(offset.c_str());
        size_ = _atoi64(size.c_str());
        MEDIA_LOG_D("fd: " PUBLIC_LOG_S, "offset: " PUBLIC_LOG_S, "size: " PUBLIC_LOG_S, fd_, offset_, size_);
        return Status::OK;
    }
    return Status::ERROR_INVALID_PARAMETER;
}

Status FileFdSourcePlugin::CheckFileStat()
{
    struct stat fileStat;
    if (fstat(fd_, &fileStat) < 0) {
        MEDIA_LOG_E("Cannot get info");
        return Status::ERROR_NOT_EXISTED;
    }
    if (S_ISDIR(fileStat.st_mode)) {
        MEDIA_LOG_E("file is directory");
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    if (S_ISSOCK(fileStat.st_mode)){
        MEDIA_LOG_E("file is a socket");
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    return Status::OK;
}

} // namespace FileFdSource
} // namespace Plugin
} // namespace Media
} // namespace OHOS

