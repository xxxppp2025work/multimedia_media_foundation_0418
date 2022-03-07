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
    struct stat* statPtr = nullptr;
    if(fstat(fd, statPtr) !=0) {
        fileSize = static_cast<size_t>(statPtr->st_size);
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

void* FileFdSourceAllocator::Alloc(size_t size)
{
    if (size == 0) {
        return nullptr;
    }
    return static_cast<void*>(new (std::nothrow) uint8_t[size]);
}

void FileFdSourceAllocator::Free(void* ptr) // NOLINT: void*
{
    if (ptr != nullptr) {
        delete[](uint8_t*) ptr;
    }
}

FileFdSourcePlugin::FileFdSourcePlugin(std::string name)
        : SourcePlugin(std::move(name)), fileSize_(0), fp_(nullptr), isSeekable_(true), position_(0)
{
    MEDIA_LOG_D("IN");
}

FileFdSourcePlugin::~FileFdSourcePlugin()
{
    MEDIA_LOG_D("IN");
    if (fp_) {
        std::fclose(fp_);
        fp_ = nullptr;
    }
}

Status FileFdSourcePlugin::Init()
{
    MEDIA_LOG_D("IN");
    mAllocator_ = std::make_shared<FileFdSourceAllocator>();
    return Status::OK;
}

Status FileFdSourcePlugin::Deinit()
{
    MEDIA_LOG_D("IN");
    CloseFile();
    return Status::OK;
}

Status FileFdSourcePlugin::Prepare()
{
    MEDIA_LOG_D("IN");
    return Status::OK;
}

Status FileFdSourcePlugin::Reset()
{
    MEDIA_LOG_D("IN");
    CloseFile();
    return Status::OK;
}

Status FileFdSourcePlugin::GetParameter(Tag tag, ValueType& value)
{
    MEDIA_LOG_D("IN");
    return Status::ERROR_UNIMPLEMENTED;
}

Status FileFdSourcePlugin::SetParameter(Tag tag, const ValueType& value)
{
    MEDIA_LOG_D("IN");
    return Status::ERROR_UNIMPLEMENTED;
}

std::shared_ptr<Allocator> FileFdSourcePlugin::GetAllocator()
{
    MEDIA_LOG_D("IN");
    return mAllocator_;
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
        MEDIA_LOG_E("Parse file name from uri fail, uri: " PUBLIC_LOG "s", source->GetSourceUri().c_str());
        return err;
    }
    return OpenFile();
}

Status FileFdSourcePlugin::Read(std::shared_ptr<Buffer>& buffer, size_t expectedLen)
{
    if (std::feof(fp_)) {
        MEDIA_LOG_W("It is the end of file!");
        return Status::END_OF_STREAM;
    }

    std::shared_ptr<Memory> bufData;

    // There is no buffer, so alloc it
    if (buffer->IsEmpty()) {
        bufData = buffer->AllocMemory(GetAllocator(), expectedLen);
    } else {
        bufData = buffer->GetMemory();
    }
    expectedLen = std::min(static_cast<size_t>(fileSize_ - position_), expectedLen);
    expectedLen = std::min(bufData->GetCapacity(), expectedLen);

    MEDIA_LOG_D("buffer position " PUBLIC_LOG PRIu64 ", expectedLen " PUBLIC_LOG "zu", position_, expectedLen);
    auto size = std::fread(bufData->GetWritableAddr(expectedLen), sizeof(char), expectedLen, fp_);
    bufData->UpdateDataSize(size);
    position_ += bufData->GetSize();
    MEDIA_LOG_D("position_: " PUBLIC_LOG  PRIu64 ", readSize: " PUBLIC_LOG "zu",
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
    MEDIA_LOG_D("fileSize_: " PUBLIC_LOG "zu", size);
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
        MEDIA_LOG_E("Seek to " PUBLIC_LOG PRIu64, offset);
        return Status::ERROR_UNKNOWN;
    }
    position_ = offset;
    if (std::feof(fp_)) {
        MEDIA_LOG_I("It is the end of file!");
    }
    MEDIA_LOG_D("seek to position_: " PUBLIC_LOG PRIu64 " success", position_);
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
            MEDIA_LOG_E("Invalid uri format: " PUBLIC_LOG "s", uri.c_str());
            return Status::ERROR_INVALID_PARAMETER;
        }
        auto pos = uri.find("fd:");
        if (pos == std::string::npos) {
            MEDIA_LOG_E("Invalid file uri format: " PUBLIC_LOG "s", uri.c_str());
            return Status::ERROR_INVALID_PARAMETER;
        }
        auto fdStartPos = uri.find_last_of("/") + 1;
        auto fdEndPos = uri.find("?");
        auto fd = uri.substr(fdStartPos, fdEndPos - fdStartPos);
        auto ofsStartPos = uri.find_first_of("=") + 1;
        auto ofsEndPos = uri.find("&");
        auto offset = uri.substr(ofsStartPos, ofsEndPos - ofsStartPos);
        auto szStartPos = uri.find_last_of("=") + 1;
        auto size = uri.substr(szStartPos);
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

Status FileFdSourcePlugin::OpenFile()
{
    MEDIA_LOG_D("IN");
    auto ret = CheckFileStat();
    if (ret != Status::OK) {
        CloseFile();
        return ret;
    }
    CloseFile();
    fp_ = fdopen(fd_, "rb");
    if (fp_ == nullptr) {
        MEDIA_LOG_E("Fail to load file from " PUBLIC_LOG_D32, fd_);
        return Status::ERROR_UNKNOWN;
    }
    fileSize_ = GetFileSize(fd_);
    MEDIA_LOG_D("fileSize_: " PUBLIC_LOG "zu", fileSize_);
    return Status::OK;
}

void FileFdSourcePlugin::CloseFile()
{
    if (fp_) {
        MEDIA_LOG_I("close file");
        std::fclose(fp_);
        fp_ = nullptr;
    }
}
} // namespace FileFdSource
} // namespace Plugin
} // namespace Media
} // namespace OHOS

