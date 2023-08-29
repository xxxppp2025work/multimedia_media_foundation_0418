/*
*
* Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#define HST_LOG_TAG "AVDemuxerPlugin"

#include "avdemuxer.h"
#include "avdemuxer_plugin.h"
#include "avsource.h"
#include "avsharedmemorybase.h"
#include <cstdio>
#include <cstring>
#include <new>
#include "foundation/cpp_ext/memory_ext.h"
#include "foundation/log.h"
#include "media_description.h"
#include "plugin/core/plugin_manager.h"
#include "plugin/plugins/demuxer/avdemuxer/avdemuxer_track_meta.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace {
    std::map<std::string, std::shared_ptr<AVInputFormat>> g_pluginInputFormat;

    static const std::map<SeekMode, MediaAVCodec::AVSeekMode> seekModeToAVSeekMode = {
            { SeekMode::SEEK_PREVIOUS_SYNC, MediaAVCodec::AVSeekMode::SEEK_MODE_PREVIOUS_SYNC },
            { SeekMode::SEEK_NEXT_SYNC, MediaAVCodec::AVSeekMode::SEEK_MODE_NEXT_SYNC },
            { SeekMode::SEEK_CLOSEST_SYNC, MediaAVCodec::AVSeekMode::SEEK_MODE_CLOSEST_SYNC}
    };
    int Sniff(const std::string& pluginName, std::shared_ptr<DataSource> dataSource);

    Status RegisterPlugins(const std::shared_ptr<Register>& reg);
} // namespace

void* AVDemuxerPlugin::DemuxerPluginAllocator::Alloc(size_t size)
{
    if (size == 0) {
        return nullptr;
    }
    return static_cast<void*>(new (std::nothrow) uint8_t[size]);
}

void AVDemuxerPlugin::DemuxerPluginAllocator::Free(void* ptr) // NOLINT: void*
{
    if (ptr) {
        auto data = static_cast<uint8_t*>(ptr);
        delete[] data;
    }
}

AVDemuxerPlugin::AVDemuxerPlugin(std::string name)
        : DemuxerPlugin(std::move(name)),
          callback_(nullptr),
          demuxer_(nullptr),
          avsource_(nullptr),
          allocator_(std::make_shared<DemuxerPluginAllocator>()),
          mediaInfo_(nullptr),
          selectedTrackIds_()
{
    MEDIA_LOG_I("ctor called, plugin name: " PUBLIC_LOG_S, pluginName_.c_str());
}

AVDemuxerPlugin::~AVDemuxerPlugin()
{
    MEDIA_LOG_D("dtor called.");
    avsource_ = nullptr;
    demuxer_ = nullptr;
}

Status AVDemuxerPlugin::Init()
{
    MEDIA_LOG_D("Init called.");
    Reset();
    return Status::OK;
}

Status AVDemuxerPlugin::Deinit()
{
    return Status::OK;
}

Status AVDemuxerPlugin::Prepare()
{
    avsource_ = MediaAVCodec::AVSourceFactory::CreateWithURI(uri_.c_str());
    if (!avsource_) {
        MEDIA_LOG_I("avsource is null");
        return Status::ERROR_NULL_POINTER;
    }
    demuxer_ = MediaAVCodec::AVDemuxerFactory::CreateWithSource(avsource_);
    return demuxer_ ? Status::OK : Status::ERROR_NULL_POINTER;
}

Status AVDemuxerPlugin::Reset()
{
    uri_ = "";
    avsource_ = nullptr;
    demuxer_ = nullptr;
    isReadVideo = false;
    audioIsEnd = false;
    videoIsEnd = false;
    return Status::OK;
}

/**
* GetParameter no need supported by demuxer
* @return return ERROR_UNIMPLEMENTED always.
*/
Status AVDemuxerPlugin::GetParameter(Tag tag, ValueType& value)
{
    switch (tag) {
        case Tag::MEDIA_PLAYBACK_SPEED:
            value = playbackSpeed_;
            break;
        default:
            break;
    }
    return Status::OK;
}

/**
* SetParameter no need supported by demuxer
* @return return ERROR_UNIMPLEMENTED always.
*/
Status AVDemuxerPlugin::SetParameter(Tag tag, const ValueType& value)
{
    switch (tag) {
        case Tag::MEDIA_PLAYBACK_SPEED:
            playbackSpeed_ = Plugin::AnyCast<double>(value);
            break;
        default:
            break;
    }
    return Status::OK;
}

std::shared_ptr<Allocator> AVDemuxerPlugin::GetAllocator()
{
    return allocator_;
}

Status AVDemuxerPlugin::SetCallback(Callback* cb)
{
    callback_ = cb;
    return Status::OK;
}

Status AVDemuxerPlugin::SetDataSource(const std::shared_ptr<DataSource>& source)
{
    seekable_ = source->GetSeekable();
    return Status::OK;
}

Status AVDemuxerPlugin::SetUri(const std::string &uri) {
    uri_ = uri;
    return Status::OK;
}

Status AVDemuxerPlugin::GetMediaInfo(MediaInfo& mediaInfo)
{
    if (!mediaInfo_ && !ParseMediaData()) {
        return Status::ERROR_WRONG_STATE;
    }
    mediaInfo = *mediaInfo_;
    return Status::OK;
}

size_t AVDemuxerPlugin::GetTrackCount()
{
    size_t trackCnt = 0;
    if (mediaInfo_) {
        trackCnt = mediaInfo_->tracks.size();
    }
    return trackCnt;
}

Status AVDemuxerPlugin::SelectTrack(int32_t trackId)
{
    if (!mediaInfo_ || !demuxer_) {
        MEDIA_LOG_E("SelectTrack called before GetMediaInfo()... or Prepare");
        return Status::ERROR_WRONG_STATE;
    }
    if (trackId < 0 || trackId >= static_cast<int32_t>(mediaInfo_->tracks.size())) {
        MEDIA_LOG_E("SelectTrack called with invalid trackId: " PUBLIC_LOG_D32 ", number of tracks: " PUBLIC_LOG
                            "d", trackId, static_cast<int>(mediaInfo_->tracks.size()));
        return Status::ERROR_INVALID_PARAMETER;
    }
    demuxer_->SelectTrackByID(trackId);
    return Status::OK;
}

Status AVDemuxerPlugin::UnselectTrack(int32_t trackId)
{
    if (!mediaInfo_ || !demuxer_) {
        MEDIA_LOG_E("UnSelectTrack called before GetMediaInfo()... or Prepare");
        return Status::ERROR_WRONG_STATE;
    }
    if (trackId < 0 || trackId >= static_cast<int32_t>(mediaInfo_->tracks.size())) {
        MEDIA_LOG_E("UnSelectTrack called with invalid trackId: " PUBLIC_LOG_D32 ", number of tracks: " PUBLIC_LOG
                            "d", trackId, static_cast<int>(mediaInfo_->tracks.size()));
        return Status::ERROR_INVALID_PARAMETER;
    }
    demuxer_->UnselectTrackByID(trackId);
    return Status::OK;
}

bool AVDemuxerPlugin::ParseMediaData()
{
    MediaAVCodec::Format sourceFormat;
    FALSE_RETURN_V(avsource_ != nullptr, false);
    avsource_->GetSourceFormat(sourceFormat);
    int32_t trackCnt = 0;
    int64_t duration = 0;
    sourceFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_COUNT, trackCnt);
    sourceFormat.GetLongValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_DURATION, duration);
    for (int32_t trackIndex = 0; trackIndex < trackCnt; trackIndex++) {
        demuxer_->SelectTrackByID(trackIndex); //
    }
    CppExt::make_unique<MediaInfo>().swap(mediaInfo_);
    mediaInfo_->general.Clear();
    mediaInfo_->tracks.reserve(trackCnt);
    for (size_t trackIndex = 0; trackIndex < trackCnt; ++trackIndex) {
        MediaAVCodec::Format trackFormat;
        avsource_->GetTrackFormat(trackFormat, trackIndex);
        int32_t trackType;
        trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_TYPE, trackType);
        if (trackType == MediaAVCodec::MEDIA_TYPE_AUD) {
            audioTrackIndex = trackIndex;
        }
        if (trackType == MediaAVCodec::MEDIA_TYPE_VID) {
            videoTrackIndex = trackIndex;
            trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, videoWidth);
            trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, videoHeight);
        }
        Meta track;
        OHOS::Media::Plugin::ConvertTrackFormatToMetaInfo(trackFormat, track);
        mediaInfo_->tracks.push_back(std::move(track));
    }
    SaveSourceFormatToMetaInfo(sourceFormat,mediaInfo_->general);
    return true;
}

void AVDemuxerPlugin::SaveSourceFormatToMetaInfo(MediaAVCodec::Format &sourceFormat, Meta &meta) {
    meta.Clear();
    // TODO
}

Status AVDemuxerPlugin::ReadFrame(Buffer& info, int32_t timeOutMs)
{
    // select track
    MediaAVCodec::AVCodecBufferInfo bufferInfo;

    uint32_t memorySize = (videoWidth * videoHeight) >> 1;
    //OH_AVMemory *memory = OH_AVMemory_Create(buffersize);
    std::shared_ptr<MediaAVCodec::AVSharedMemoryBase> sharedMemory =
            std::make_shared<MediaAVCodec::AVSharedMemoryBase>(memorySize, MediaAVCodec::AVSharedMemory::FLAGS_READ_WRITE, "userBuffer");
    FALSE_RETURN_V(sharedMemory != nullptr, Status::ERROR_NULL_POINTER);
    MediaAVCodec::AVCodecBufferFlag bufferFlag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_NONE;
    int32_t ret;
    if (!audioIsEnd && !isReadVideo) {
        ret = demuxer_->ReadSample(audioTrackIndex, sharedMemory, bufferInfo, bufferFlag);
        if (ret == 0 && bufferFlag == MediaAVCodec::AVCODEC_BUFFER_FLAG_EOS) {
            audioIsEnd = true;
        }
    }
    if (!videoIsEnd && isReadVideo) {
        ret = demuxer_->ReadSample(videoTrackIndex, sharedMemory, bufferInfo, bufferFlag);
        if (ret == 0 && bufferFlag == MediaAVCodec::AVCODEC_BUFFER_FLAG_EOS) {
            videoIsEnd = true;
        }
    }
    if (!videoIsEnd && !audioIsEnd) {
        isReadVideo = !isReadVideo;
    }
    if (audioIsEnd && !videoIsEnd) {
        isReadVideo = true;
    }
    if (!audioIsEnd && videoIsEnd) {
        isReadVideo = false;
    }
    auto data = info.AllocMemory(allocator_, bufferInfo.size);
    if (data) {
        size_t writeSize = data->Write(sharedMemory->GetBase(), bufferInfo.size);
        FALSE_LOG_MSG(writeSize == static_cast<size_t>(bufferInfo.size), "Copy data failed.");
    }
}

/**
* SeekTo seek operation
* @param trackId  -1 for unspecified, >= 0 for specific trackid
* @param seekTime
* @param mode
* @param realSeekTime
* @return operation result.
*/
Status AVDemuxerPlugin::SeekTo(int32_t trackId, int64_t seekTime, SeekMode mode, int64_t& realSeekTime)
{
    FALSE_RETURN_V(mode != SeekMode::SEEK_CLOSEST, Status::ERROR_INVALID_OPERATION); // avdemuxer not support
    int32_t ret = demuxer_->SeekToTime(seekTime, seekModeToAVSeekMode.at(mode));
    if (ret != 0) {
        printf("SeekToTime is failed\n");
    }
    return Status::OK;
}

PLUGIN_DEFINITION(AVDemuxer, LicenseType::LGPL, RegisterPlugins, [] { g_pluginInputFormat.clear(); });
} // namespace Plugin
} // namespace Media
} // namespace OHOS
