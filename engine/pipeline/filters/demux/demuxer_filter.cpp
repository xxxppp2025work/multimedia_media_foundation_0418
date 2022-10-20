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

#define HST_LOG_TAG "DemuxerFilter"

#include "demuxer_filter.h"
#include <algorithm>
#include "compatible_check.h"
#include "factory/filter_factory.h"
#include "foundation/log.h"
#include "pipeline/filters/common/plugin_utils.h"
#include "plugin/common/plugin_time.h"
#include "utils/constants.h"
#include "utils/steady_clock.h"
#include "utils/dump_buffer.h"

namespace {
    std::set<OHOS::Media::Plugin::MetaID> g_parameterSet = {
        OHOS::Media::Plugin::MetaID::MIME,
        OHOS::Media::Plugin::MetaID::TRACK_ID,
        OHOS::Media::Plugin::MetaID::AUDIO_SAMPLE_RATE,
        OHOS::Media::Plugin::MetaID::AUDIO_SAMPLE_FORMAT,
        OHOS::Media::Plugin::MetaID::AUDIO_CHANNELS,
        OHOS::Media::Plugin::MetaID::AUDIO_CHANNEL_LAYOUT,
        OHOS::Media::Plugin::MetaID::BITS_PER_CODED_SAMPLE,
        OHOS::Media::Plugin::MetaID::AUDIO_SAMPLE_PER_FRAME,
        OHOS::Media::Plugin::MetaID::MEDIA_TYPE,
        OHOS::Media::Plugin::MetaID::MEDIA_BITRATE,
    };
    /*
     * READ_FRAME_SIZE indicates the bytes of every frame.
     * Now this condition only support wav because raw media don't go through decorder filter.
     * For mp3 we find that its every frame size is fixed by ffmpeg_demuxer_plugin.So we can assign a fixed value for
     * READ_FRAME_SIZE to make this condition run correctly.
     * For flac or other media format. We find that every frame size of flac file is different. It makes us confusedly.
     * Now we can't sovle this problem temporarily.
     * We assume it should be provided a interface by north to make us know how much size of every frame explicitly.
     */
    constexpr uint32_t READ_FRAME_SIZE = 4096;
}

namespace OHOS {
namespace Media {
namespace Pipeline {
static AutoRegisterFilter<DemuxerFilter> g_registerFilterHelper("builtin.player.demuxer");

class DemuxerFilter::DataSourceImpl : public Plugin::DataSourceHelper {
public:
    explicit DataSourceImpl(const DemuxerFilter& filter);
    ~DataSourceImpl() override = default;
    Plugin::Status ReadAt(int64_t offset, std::shared_ptr<Plugin::Buffer>& buffer, size_t expectedLen) override;
    Plugin::Status GetSize(size_t& size) override;
    Plugin::Seekable GetSeekable() override;

private:
    const DemuxerFilter& filter;
};

DemuxerFilter::DataSourceImpl::DataSourceImpl(const DemuxerFilter& filter) : filter(filter)
{
}

/**
 * ReadAt Plugin::DataSource::ReadAt implementation.
 * @param offset offset in media stream.
 * @param buffer caller allocate real buffer.
 * @param expectedLen buffer size wanted to read.
 * @return read result.
 */
Plugin::Status DemuxerFilter::DataSourceImpl::ReadAt(int64_t offset, std::shared_ptr<Plugin::Buffer>& buffer,
                                                     size_t expectedLen)
{
    if (!buffer || buffer->IsEmpty() || expectedLen == 0 || !filter.IsOffsetValid(offset)) {
        MEDIA_LOG_E("ReadAt failed, buffer empty: " PUBLIC_LOG_D32 ", expectedLen: " PUBLIC_LOG_D32
                    ", offset: " PUBLIC_LOG_D64, !buffer, static_cast<int>(expectedLen), offset);
        return Plugin::Status::ERROR_UNKNOWN;
    }
    Plugin::Status rtv = Plugin::Status::OK;
    switch (filter.pluginState_.load()) {
        case DemuxerState::DEMUXER_STATE_NULL:
            rtv = Plugin::Status::ERROR_WRONG_STATE;
            MEDIA_LOG_E("ReadAt error due to DEMUXER_STATE_NULL");
            break;
        case DemuxerState::DEMUXER_STATE_PARSE_HEADER: {
            if (filter.getRange_(static_cast<uint64_t>(offset), expectedLen, buffer)) {
                DUMP_BUFFER2FILE("demuxer_input_peek.data", buffer);
            } else {
                rtv = Plugin::Status::ERROR_NOT_ENOUGH_DATA;
            }
            break;
        }
        case DemuxerState::DEMUXER_STATE_PARSE_FRAME: {
            if (filter.getRange_(static_cast<uint64_t>(offset), expectedLen, buffer)) {
                DUMP_BUFFER2LOG("Demuxer GetRange", buffer, offset);
                DUMP_BUFFER2FILE("demuxer_input_get.data", buffer);
            } else {
                rtv = Plugin::Status::END_OF_STREAM;
            }
            break;
        }
        default:
            break;
    }
    return rtv;
}

Plugin::Status DemuxerFilter::DataSourceImpl::GetSize(size_t& size)
{
    size = filter.mediaDataSize_;
    return (filter.mediaDataSize_ > 0) ? Plugin::Status::OK : Plugin::Status::ERROR_WRONG_STATE;
}

Plugin::Seekable DemuxerFilter::DataSourceImpl::GetSeekable()
{
    return filter.seekable_;
}

class DemuxerMediaSource {
public:
    virtual ~DemuxerMediaSource() = default;
    virtual void MediaTypeFound(std::string pluginName) = 0;
    virtual ErrorCode ReadFrame(AVBuffer& buffer, uint32_t& trackId) = 0;
    virtual Plugin::Status GetMediaInfo(Plugin::MediaInfoHelper& mediaInfoHelper) = 0;
};

class DemuxerSource : public DemuxerMediaSource {
public:
    DemuxerSource(DemuxerFilter* filter) : filter_(filter) {}
    void MediaTypeFound(std::string pluginName);
    ErrorCode ReadFrame(AVBuffer& buffer, uint32_t& trackId);
    Plugin::Status GetMediaInfo(Plugin::MediaInfoHelper& mediaInfoHelper);

private:
    DemuxerFilter* filter_;
};

class DemuxerStream : public DemuxerMediaSource {
public:

    DemuxerStream(DemuxerFilter* filter) : filter_(filter) {}

    void MediaTypeFound(std::string pluginName);
    ErrorCode ReadFrame(AVBuffer& buffer, uint32_t& trackId);
    Plugin::Status GetMediaInfo(Plugin::MediaInfoHelper& mediaInfoHelper);

private:
    DemuxerFilter* filter_;
    uint32_t audioSampleRate_;
    uint32_t audioChannels_;
    uint32_t bitsPerCodeSample_;
    int64_t byteRate_;
};

ErrorCode DemuxerSource::ReadFrame(AVBuffer& buffer, uint32_t& trackId)
{
    MEDIA_LOG_DD("ReadFrame called");
    auto rtv = filter_->plugin_->ReadFrame(buffer, 0);
    ErrorCode result = ErrorCode::ERROR_UNKNOWN;
    if (rtv == Plugin::Status::OK) {
        trackId = buffer.trackID;
        result = ErrorCode::SUCCESS;
    }
    MEDIA_LOG_DD("ReadFrame return with rtv = " PUBLIC_LOG_D32, static_cast<int32_t>(rtv));
    return (rtv != Plugin::Status::END_OF_STREAM) ? result : ErrorCode::END_OF_STREAM;
}

ErrorCode DemuxerStream::ReadFrame(AVBuffer& buffer, uint32_t& trackId)
{
    auto rtv = Plugin::Status::ERROR_UNKNOWN;
    buffer.AllocMemory(nullptr, READ_FRAME_SIZE);
    std::shared_ptr<Plugin::Buffer> bufferPtr(&buffer, [](Plugin::Buffer *) {});
    FALSE_RETURN_V(buffer.GetMemory() != nullptr, ErrorCode::ERROR_NO_MEMORY);
    rtv = filter_->dataSource_->ReadAt(filter_->offset_, bufferPtr, READ_FRAME_SIZE);
    if (rtv != Plugin::Status::OK) {
        MEDIA_LOG_E("Read Data Error");
    }
    int64_t ptsPackage;
    ptsPackage = filter_->offset_ > 0 ? filter_->offset_ : 0;
    int64_t pts;
    Plugin::Ms2HstTime(ptsPackage * 1000 / byteRate_, pts); // 1000
    buffer.pts = pts;
    trackId = buffer.trackID;
    filter_->offset_ += buffer.GetMemory()->GetSize();
    return (rtv != Plugin::Status::END_OF_STREAM) ? ErrorCode::SUCCESS : ErrorCode::END_OF_STREAM;
}

Plugin::Status DemuxerSource::GetMediaInfo(Plugin::MediaInfoHelper& mediaInfoHelper)
{
    return filter_->plugin_->GetMediaInfo(mediaInfoHelper);
}

Plugin::Status DemuxerStream::GetMediaInfo(Plugin::MediaInfoHelper& mediaInfoHelper)
{
    filter_->Convert2MediaInfoHelper(filter_->tagMap_, mediaInfoHelper);
    filter_->tagMap_.Get<Tag::AUDIO_SAMPLE_RATE>(audioSampleRate_);
    filter_->tagMap_.Get<Tag::AUDIO_CHANNELS>(audioChannels_);
    filter_->tagMap_.Get<Tag::BITS_PER_CODED_SAMPLE>(bitsPerCodeSample_);
    byteRate_ = audioSampleRate_ * static_cast<uint64_t>(audioChannels_) * bitsPerCodeSample_ / 8;
    return Plugin::Status::OK;
}

void DemuxerSource::MediaTypeFound(std::string pluginName)
{
    if (filter_->InitPlugin(std::move(pluginName))) {
        filter_->task_->Start();
    } else {
        MEDIA_LOG_E("MediaTypeFound init plugin error.");
        filter_->OnEvent({filter_->name_, EventType::EVENT_ERROR,
                          ErrorCode::ERROR_UNSUPPORTED_FORMAT});
    }
}

void DemuxerStream::MediaTypeFound(std::string pluginName)
{
    filter_->pluginState_ = DemuxerFilter::DemuxerState::DEMUXER_STATE_PARSE_HEADER;
    filter_->task_->Start();
}

DemuxerFilter::DemuxerFilter(std::string name)
    : FilterBase(std::move(name)),
      seekable_(Plugin::Seekable::INVALID),
      uriSuffix_(),
      mediaDataSize_(0),
      offset_(0),
      task_(nullptr),
      dataPacker_(nullptr),
      pluginName_(),
      plugin_(nullptr),
      pluginState_(DemuxerState::DEMUXER_STATE_NULL),
      pluginAllocator_(nullptr),
      dataSource_(std::make_shared<DataSourceImpl>(*this)),
      mediaMetaData_()
{
    filterType_ = FilterType::DEMUXER;
    dataPacker_ = std::make_shared<DataPacker>();
    task_ = std::make_shared<OSAL::Task>("DemuxerFilter");
    MEDIA_LOG_D("ctor called");
}

DemuxerFilter::~DemuxerFilter()
{
    MEDIA_LOG_I("dtor called");
    if (task_) {
        task_->Stop();
    }
    if (plugin_) {
        plugin_->Deinit();
    }
}

void DemuxerFilter::Init(EventReceiver* receiver, FilterCallback* callback)
{
    this->eventReceiver_ = receiver;
    this->callback_ = callback;
    inPorts_.clear();
    outPorts_.clear();
    inPorts_.push_back(std::make_shared<Pipeline::InPort>(this, PORT_NAME_DEFAULT));
    state_ = FilterState::INITIALIZED;
}

ErrorCode DemuxerFilter::Start()
{
    MEDIA_LOG_I("Start called.");
    if (task_) {
        task_->Start();
    }
    return FilterBase::Start();
}

ErrorCode DemuxerFilter::Stop()
{
    MEDIA_LOG_I("Stop called.");
    dataPacker_->Stop();
    if (task_) {
        task_->Stop();
    }
    Reset();
    if (!outPorts_.empty()) {
        PortInfo portInfo;
        portInfo.type = PortType::OUT;
        portInfo.ports.reserve(outPorts_.size());
        for (const auto& outPort : outPorts_) {
            portInfo.ports.push_back({outPort->GetName(), false});
        }
        if (callback_) {
            callback_->OnCallback(FilterCallbackType::PORT_REMOVE, static_cast<Filter*>(this), portInfo);
        }
    }
    return FilterBase::Stop();
}

ErrorCode DemuxerFilter::Pause()
{
    MEDIA_LOG_I("Pause called");
    return FilterBase::Pause();
}

void DemuxerFilter::FlushStart()
{
    MEDIA_LOG_I("FlushStart entered");
    task_->Pause();
    dataPacker_->Flush();
}

void DemuxerFilter::FlushEnd()
{
    MEDIA_LOG_I("FlushEnd entered");
    if (task_) {
        task_->Start();
    }
}

ErrorCode DemuxerFilter::SetParameter(int32_t key, const Plugin::Any& value)
{
    if (key == APP_DEMUXER_PARAMS) {
        tagMap_ = Plugin::AnyCast<Plugin::TagMap>(value);
        return ErrorCode::SUCCESS;
    }
    FALSE_RETURN_V_MSG(plugin_ != nullptr, ErrorCode::ERROR_INVALID_OPERATION, "plugin is nullptr");
    return TranslatePluginStatus(plugin_->SetParameter(static_cast<Plugin::Tag>(key), value));
}

ErrorCode DemuxerFilter::GetParameter(int32_t key, Plugin::Any& value)
{
    FALSE_RETURN_V_MSG(plugin_ != nullptr, ErrorCode::ERROR_INVALID_OPERATION, "plugin is nullptr");
    return TranslatePluginStatus(plugin_->SetParameter(static_cast<Plugin::Tag>(key), value));
}

ErrorCode DemuxerFilter::Prepare()
{
    MEDIA_LOG_I("Prepare called");
    DUMP_BUFFER2FILE_PREPARE();
    dataPacker_->Start();
    pluginState_ = DemuxerState::DEMUXER_STATE_NULL;
    task_->RegisterHandler([this] { DemuxerLoop(); });
    Pipeline::WorkMode mode;
    GetInPort(PORT_NAME_DEFAULT)->Activate({Pipeline::WorkMode::PULL, Pipeline::WorkMode::PUSH}, mode);
    if (mode == Pipeline::WorkMode::PULL) {
        dataPacker_->Flush();
        ActivatePullMode();
    } else {
        ActivatePushMode();
    }
    state_ = FilterState::PREPARING;
    return ErrorCode::SUCCESS;
}

ErrorCode DemuxerFilter::PushData(const std::string& inPort, const AVBufferPtr& buffer, int64_t offset)
{
    MEDIA_LOG_D("PushData for port: " PUBLIC_LOG_S, inPort.c_str());
    if (buffer->flag & BUFFER_FLAG_EOS) {
        dataPacker_->SetEos();
    } else {
        dataPacker_->PushData(std::move(buffer), offset);
    }
    return ErrorCode::SUCCESS;
}

bool DemuxerFilter::Negotiate(const std::string& inPort,
                              const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                              Plugin::Capability& negotiatedCap,
                              const Plugin::TagMap& upstreamParams,
                              Plugin::TagMap& downstreamParams)
{
    (void)inPort;
    (void)upstreamCap;
    (void)negotiatedCap;
    (void)upstreamParams;
    (void)downstreamParams;
    return true;
}

bool DemuxerFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta,
                              Plugin::TagMap &upstreamParams, Plugin::TagMap &downstreamParams)
{
    (void)downstreamParams;
    (void)upstreamMeta->GetUint64(Plugin::MetaID::MEDIA_FILE_SIZE, mediaDataSize_);
    int32_t seekable = static_cast<int32_t>(seekable_);
    if (upstreamMeta->GetInt32(Plugin::MetaID::MEDIA_SEEKABLE, seekable)) {
        seekable_ = static_cast<Plugin::Seekable>(seekable);
    }
    if (tagMap_.Empty()) {
        source_ = std::make_shared<DemuxerSource>(this);
        typeFinder_ = std::make_shared<TypeFinder>();
    } else {
        source_ = std::make_shared<DemuxerStream>(this);
        typeFinder_ = std::make_shared<EmptyTypeFinder>();
    }
    upstreamMeta->GetString(Plugin::MetaID::MEDIA_FILE_EXTENSION, uriSuffix_);
    return true;
}

ErrorCode DemuxerFilter::SeekTo(int64_t pos, Plugin::SeekMode mode)
{
    if (!plugin_) {
        MEDIA_LOG_E("SeekTo failed due to no valid plugin");
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    auto rtv = TranslatePluginStatus(plugin_->SeekTo(-1, pos, mode));
    if (rtv != ErrorCode::SUCCESS) {
        MEDIA_LOG_E("SeekTo failed with return value: " PUBLIC_LOG_D32, static_cast<int>(rtv));
    }
    return rtv;
}

std::vector<std::shared_ptr<Plugin::Meta>> DemuxerFilter::GetStreamMetaInfo() const
{
    return mediaMetaData_.trackMetas;
}

std::shared_ptr<Plugin::Meta> DemuxerFilter::GetGlobalMetaInfo() const
{
    return mediaMetaData_.globalMeta;
}

void DemuxerFilter::Reset()
{
    mediaMetaData_.globalMeta.reset();
    mediaMetaData_.trackMetas.clear();
    mediaMetaData_.trackInfos.clear();
}

bool DemuxerFilter::CreatePlugin(std::string pluginName)
{
    if (plugin_) {
        plugin_->Deinit();
    }
    plugin_ = Plugin::PluginManager::Instance().CreateDemuxerPlugin(pluginName);
    if (!plugin_ || plugin_->Init() != Plugin::Status::OK) {
        MEDIA_LOG_E("CreatePlugin " PUBLIC_LOG_S " failed.", pluginName.c_str());
        return false;
    }
    plugin_->SetCallback(this);
    pluginAllocator_ = plugin_->GetAllocator();
    pluginName_.swap(pluginName);
    return true;
}

bool DemuxerFilter::InitPlugin(std::string pluginName)
{
    if (pluginName.empty()) {
        return false;
    }
    if (pluginName_ != pluginName) {
        FALSE_RETURN_V(CreatePlugin(std::move(pluginName)), false);
    } else {
        if (plugin_->Reset() != Plugin::Status::OK) {
            FALSE_RETURN_V(CreatePlugin(std::move(pluginName)), false);
        }
    }
    MEDIA_LOG_I("InitPlugin, " PUBLIC_LOG_S " used.", pluginName_.c_str());
    (void)plugin_->SetDataSource(std::dynamic_pointer_cast<Plugin::DataSourceHelper>(dataSource_));
    pluginState_ = DemuxerState::DEMUXER_STATE_PARSE_HEADER;
    return plugin_->Prepare() == Plugin::Status::OK;
}

void DemuxerFilter::ActivatePullMode()
{
    MEDIA_LOG_D("ActivatePullMode called");
    checkRange_ = [this](uint64_t offset, uint32_t size) {
        uint64_t curOffset = offset;
        if (dataPacker_->IsDataAvailable(offset, size, curOffset)) {
            return true;
        }
        MEDIA_LOG_DD("IsDataAvailable false, require offset " PUBLIC_LOG_D64 ", DataPacker data offset end - curOffset "
                     PUBLIC_LOG_D64, offset, curOffset);
        AVBufferPtr bufferPtr = std::make_shared<AVBuffer>();
        bufferPtr->AllocMemory(pluginAllocator_, size);
        auto ret = inPorts_.front()->PullData(curOffset, size, bufferPtr);
        if (ret == ErrorCode::SUCCESS) {
            dataPacker_->PushData(std::move(bufferPtr), curOffset);
            return true;
        } else if (ret == ErrorCode::END_OF_STREAM) {
            // hasDataToRead is ture if there is some data in data packer can be read.
            bool hasDataToRead = offset < curOffset && (!dataPacker_->IsEmpty());
            if (hasDataToRead) {
                dataPacker_->SetEos();
            } else {
                dataPacker_->Flush();
            }
            return hasDataToRead;
        } else {
            MEDIA_LOG_E("PullData from source filter failed " PUBLIC_LOG_D32, ret);
        }
        return false;
    };
    peekRange_ = [this](uint64_t offset, size_t size, AVBufferPtr& bufferPtr) -> bool {
        if (checkRange_(offset, size)) {
            return dataPacker_->PeekRange(offset, size, bufferPtr);
        }
        return false;
    };
    getRange_ = [this](uint64_t offset, size_t size, AVBufferPtr& bufferPtr) -> bool {
        if (checkRange_(offset, size)) {
            auto ret = dataPacker_->GetRange(offset, size, bufferPtr);
            return ret;
        }
        return false;
    };
    typeFinder_->Init(uriSuffix_, mediaDataSize_, checkRange_, peekRange_);
    std::string type = typeFinder_->FindMediaType();
    MEDIA_LOG_I("FindMediaType result : type : " PUBLIC_LOG_S ", uriSuffix_ : " PUBLIC_LOG_S ", mediaDataSize_ : "
                        PUBLIC_LOG_D64, type.c_str(), uriSuffix_.c_str(), mediaDataSize_);
    source_->MediaTypeFound(std::move(type));
}

void DemuxerFilter::ActivatePushMode()
{
    MEDIA_LOG_D("ActivatePushMode called");
    checkRange_ = [this](uint64_t offset, uint32_t size) {
        return !dataPacker_->IsEmpty(); // True if there is some data
    };
    peekRange_ = [this](uint64_t offset, size_t size, AVBufferPtr& bufferPtr) -> bool {
        return dataPacker_->PeekRange(offset, size, bufferPtr);
    };
    getRange_ = [this](uint64_t offset, size_t size, AVBufferPtr& bufferPtr) -> bool {
        // In push mode, ignore offset, always get data from the start of the data packer.
        return dataPacker_->GetRange(size, bufferPtr);
    };
    typeFinder_->Init(uriSuffix_, mediaDataSize_, checkRange_, peekRange_);
    typeFinder_->FindMediaTypeAsync([this](std::string pluginName) { source_->MediaTypeFound(std::move(pluginName)); });
}

void DemuxerFilter::InitMediaMetaData(const Plugin::MediaInfoHelper& mediaInfo)
{
    mediaMetaData_.globalMeta = std::make_shared<Plugin::Meta>(mediaInfo.globalMeta);
    mediaMetaData_.trackMetas.clear();
    int trackCnt = 0;
    for (auto& trackMeta : mediaInfo.trackMeta) {
        mediaMetaData_.trackMetas.push_back(std::make_shared<Plugin::Meta>(trackMeta));
        if (!trackMeta.Empty()) {
            ++trackCnt;
        }
    }
    mediaMetaData_.trackInfos.reserve(trackCnt);
}

bool DemuxerFilter::IsOffsetValid(int64_t offset) const
{
    if (seekable_ == Plugin::Seekable::SEEKABLE) {
        return mediaDataSize_ == 0 || offset <= static_cast<int64_t>(mediaDataSize_);
    }
    return true;
}

bool DemuxerFilter::PrepareStreams(const Plugin::MediaInfoHelper& mediaInfo)
{
    MEDIA_LOG_I("PrepareStreams called");
    InitMediaMetaData(mediaInfo);
    outPorts_.clear();
    int streamCnt = mediaInfo.trackMeta.size();
    PortInfo portInfo;
    portInfo.type = PortType::OUT;
    portInfo.ports.reserve(streamCnt);
    int audioTrackCnt = 0;
    for (int i = 0; i < streamCnt; ++i) {
        if (mediaInfo.trackMeta[i].Empty()) {
            MEDIA_LOG_E("PrepareStreams, unsupported stream with trackId = " PUBLIC_LOG_D32, i);
            continue;
        }
        std::string mime;
        uint32_t trackId = 0;
        if (!mediaInfo.trackMeta[i].GetString(Plugin::MetaID::MIME, mime) ||
            !mediaInfo.trackMeta[i].GetUint32(Plugin::MetaID::TRACK_ID, trackId)) {
            MEDIA_LOG_E("PrepareStreams failed to extract mime or trackId.");
            continue;
        }
        if (IsAudioMime(mime)) {
            MEDIA_LOG_D("PrepareStreams, audio stream with trackId = " PUBLIC_LOG_U32 ".", trackId);
            if (audioTrackCnt == 1) {
                MEDIA_LOG_E("PrepareStreams, discard audio track: " PUBLIC_LOG_D32 ".", trackId);
                continue;
            }
            ++audioTrackCnt;
        }
        auto port = std::make_shared<OutPort>(this, NamePort(mime));
        MEDIA_LOG_I("PrepareStreams, trackId: " PUBLIC_LOG_D32 ", portName: " PUBLIC_LOG_S,
                    i, port->GetName().c_str());
        outPorts_.push_back(port);
        portInfo.ports.push_back({port->GetName(), IsRawAudio(mime)});
        mediaMetaData_.trackInfos.emplace_back(trackId, std::move(port), true);
    }
    if (portInfo.ports.empty()) {
        MEDIA_LOG_E("PrepareStreams failed due to no valid port.");
        return false;
    }
    ErrorCode ret = ErrorCode::SUCCESS;
    if (callback_) {
        ret = callback_->OnCallback(FilterCallbackType::PORT_ADDED, static_cast<Filter*>(this), portInfo);
    }
    return ret == ErrorCode::SUCCESS;
}

std::shared_ptr<Plugin::Meta> DemuxerFilter::GetTrackMeta(uint32_t trackId)
{
    uint32_t streamTrackId = 0;
    for (auto meta : mediaMetaData_.trackMetas) {
        if (meta->GetUint32(Plugin::MetaID::TRACK_ID, streamTrackId)
            && streamTrackId == trackId) {
            return meta;
        }
    }
    return nullptr;
}

void DemuxerFilter::SendEventEos()
{
    MEDIA_LOG_I("SendEventEos called");
    AVBufferPtr bufferPtr = std::make_shared<AVBuffer>();
    bufferPtr->flag = BUFFER_FLAG_EOS;
    for (const auto& stream : mediaMetaData_.trackInfos) {
        stream.port->PushData(bufferPtr, -1);
    }
}

void DemuxerFilter::HandleFrame(const AVBufferPtr& bufferPtr, uint32_t trackId)
{
    for (auto& stream : mediaMetaData_.trackInfos) {
        if (stream.trackId != trackId) {
            continue;
        }
        stream.port->PushData(bufferPtr, -1);
        break;
    }
}

void DemuxerFilter::UpdateStreamMeta(std::shared_ptr<Plugin::Meta>& streamMeta, Plugin::Capability& negotiatedCap,
    Plugin::TagMap& downstreamParams)
{
    auto type = Plugin::MediaType::UNKNOWN;
    streamMeta->GetData(Plugin::MetaID::MEDIA_TYPE, type);
    if (type == Plugin::MediaType::AUDIO) {
        uint32_t channels = 2, outputChannels = 2;
        Plugin::AudioChannelLayout channelLayout = Plugin::AudioChannelLayout::STEREO;
        Plugin::AudioChannelLayout outputChannelLayout = Plugin::AudioChannelLayout::STEREO;
        FALSE_LOG(streamMeta->GetUint32(Plugin::MetaID::AUDIO_CHANNELS, channels));
        FALSE_LOG(streamMeta->GetData(Plugin::MetaID::AUDIO_CHANNEL_LAYOUT, channelLayout));

        FALSE_LOG(downstreamParams.Get<Tag::AUDIO_OUTPUT_CHANNELS>(outputChannels));
        FALSE_LOG(downstreamParams.Get<Tag::AUDIO_OUTPUT_CHANNEL_LAYOUT>(outputChannelLayout));
        if (channels <= outputChannels) {
            outputChannels = channels;
            outputChannelLayout = channelLayout;
        }
        streamMeta->SetUint32(Plugin::MetaID::AUDIO_OUTPUT_CHANNELS, outputChannels);
        streamMeta->SetData(Plugin::MetaID::AUDIO_OUTPUT_CHANNEL_LAYOUT, outputChannelLayout);
    } else if (type == Plugin::MediaType::VIDEO) {
        if (negotiatedCap.keys.count(Capability::Key::VIDEO_BIT_STREAM_FORMAT)) {
            auto vecVdBitStreamFormat = Plugin::AnyCast<std::vector<Plugin::VideoBitStreamFormat>>(
                negotiatedCap.keys[Capability::Key::VIDEO_BIT_STREAM_FORMAT]);
            if (!vecVdBitStreamFormat.empty()) {
                (void)plugin_->SetParameter(Tag::VIDEO_BIT_STREAM_FORMAT, vecVdBitStreamFormat[0]);
            }
        }
    }
}

void DemuxerFilter::NegotiateDownstream()
{
    PROFILE_BEGIN("NegotiateDownstream profile begins.");
    for (auto& stream : mediaMetaData_.trackInfos) {
        if (stream.needNegoCaps) {
            Capability caps;
            MEDIA_LOG_I("demuxer negotiate with trackId: " PUBLIC_LOG_U32, stream.trackId);
            auto streamMeta = GetTrackMeta(stream.trackId);
            auto tmpCap = MetaToCapability(*streamMeta);
            Plugin::TagMap upstreamParams;
            Plugin::TagMap downstreamParams;
            upstreamParams.Insert<Tag::MEDIA_SEEKABLE>(seekable_);
            if (stream.port->Negotiate(tmpCap, caps, upstreamParams, downstreamParams)) {
                UpdateStreamMeta(streamMeta, caps, downstreamParams);
                if (stream.port->Configure(streamMeta, upstreamParams, downstreamParams)) {
                    stream.needNegoCaps = false;
                }
            } else {
                task_->PauseAsync();
                MEDIA_LOG_E("NegotiateDownstream failed error.");
                OnEvent({name_, EventType::EVENT_ERROR, ErrorCode::ERROR_UNSUPPORTED_FORMAT});
            }
        }
    }
    PROFILE_END("NegotiateDownstream end.");
}

void DemuxerFilter::Convert2MediaInfoHelper(Plugin::TagMap& tagMap, Plugin::MediaInfoHelper& dest)
{
    for (auto const & global : tagMap) {
        dest.globalMeta.SetData(Plugin::MetaID(global.first), global.second);
    }
    dest.trackMeta.resize(1);
    for (auto const &meta : tagMap) {
        if (g_parameterSet.count(Plugin::MetaID(meta.first))) {
            dest.trackMeta[0].SetData(Plugin::MetaID(meta.first), meta.second);
        }
    }
}

void DemuxerFilter::DemuxerLoop()
{
    if (pluginState_.load() == DemuxerState::DEMUXER_STATE_PARSE_FRAME) {
        AVBufferPtr bufferPtr = std::make_shared<AVBuffer>();
        uint32_t streamIndex = 0;
        auto rtv = source_->ReadFrame(*bufferPtr, streamIndex);
        if (rtv == ErrorCode::SUCCESS) {
            DUMP_BUFFER2LOG("Demuxer Output", bufferPtr, 0);
            DUMP_BUFFER2FILE("demuxer_output.data", bufferPtr);
            HandleFrame(bufferPtr, streamIndex);
        } else {
            SendEventEos();
            task_->PauseAsync();
            if (rtv != ErrorCode::END_OF_STREAM) {
                MEDIA_LOG_E("ReadFrame failed with rtv = " PUBLIC_LOG_D32, CppExt::to_underlying(rtv));
            }
        }
    } else {
        Plugin::MediaInfoHelper mediaInfo;
        PROFILE_BEGIN();
        Plugin::Status ret = Plugin::Status::OK;
        source_->GetMediaInfo(mediaInfo);
        if (ret == Plugin::Status::OK && PrepareStreams(mediaInfo)) {
            PROFILE_END("Succeed to extract mediainfo.");
            NegotiateDownstream();
            pluginState_ = DemuxerState::DEMUXER_STATE_PARSE_FRAME;
            state_ = FilterState::READY;
            OnEvent({name_, EventType::EVENT_READY, {}});
        } else {
            task_->PauseAsync();
            MEDIA_LOG_E("demuxer filter parse meta failed");
            OnEvent({name_, EventType::EVENT_ERROR, ErrorCode::ERROR_UNKNOWN});
        }
    }
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
