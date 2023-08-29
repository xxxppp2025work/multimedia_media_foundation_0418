/*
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

#ifdef VIDEO_SUPPORT

#define HST_LOG_TAG "VideoCodecDecoderFilter"

#include <format.h>
#include <media_description.h>
#include <sys/stat.h>
#include <string>
#include "avcodec_codec_name.h"
#include "avcodec_common.h"
#include "avcodec_video_decoder.h"
#include "avsource.h"
#include "avdemuxer.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "foundation/osal/utils/util.h"
#include "foundation/utils/steady_clock.h"
#include "pipeline/filters/codec/video_decoder/video_codec_decoder_filter.h"
#include "pipeline/factory/filter_factory.h"
#include "pipeline/filters/codec/codec_filter_factory.h"

namespace {
constexpr uint32_t DEFAULT_TRY_DECODE_TIME = 20;
const uint32_t DEFAULT_IN_BUFFER_POOL_SIZE = 8;
/*constexpr uint8_t H264_NALU_TYPE = 0x1f;
constexpr uint32_t START_CODE_SIZE = 4;
constexpr uint8_t SPS = 7;
constexpr uint8_t PPS = 8;*/
}

namespace OHOS {
namespace Media {
namespace Pipeline {
class VDecSignal {
public:
    std::mutex inMutex_;
    std::mutex outMutex_;
    std::condition_variable inCond_;
    std::condition_variable outCond_;
    std::queue<uint32_t> inQueue_;
    std::queue<uint32_t> outQueue_;
    std::queue<std::shared_ptr<MediaAVCodec::AVSharedMemory>> inBufferQueue_;
    std::queue<std::shared_ptr<MediaAVCodec::AVSharedMemory>> outBufferQueue_;
    std::queue<MediaAVCodec::AVCodecBufferInfo> infoQueue_;
    std::queue<MediaAVCodec::AVCodecBufferFlag> flagQueue_;
};

class VDecCallback : public MediaAVCodec::AVCodecCallback, public NoCopyable {
public:
    explicit VDecCallback(std::shared_ptr<VDecSignal> signal);
    virtual ~VDecCallback() = default;

    void OnError(MediaAVCodec::AVCodecErrorType errorType, int32_t errorCode) override;
    void OnOutputFormatChanged(const MediaAVCodec::Format &format) override;
    void OnInputBufferAvailable(uint32_t index, std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) override;
    void OnOutputBufferAvailable(uint32_t index, MediaAVCodec::AVCodecBufferInfo info, MediaAVCodec::AVCodecBufferFlag flag,
                                 std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) override;

private:
    std::shared_ptr<VDecSignal> signal_;
};

VDecCallback::VDecCallback(std::shared_ptr<VDecSignal> signal) : signal_(signal)  {}

void VDecCallback::OnError(MediaAVCodec::AVCodecErrorType errorType, int32_t errorCode) {
    MEDIA_LOG_I("VDecCallback::OnError errorType " PUBLIC_LOG_D32 " errorCode " PUBLIC_LOG_D32, errorType, errorCode);
}

void VDecCallback::OnOutputFormatChanged(const MediaAVCodec::Format &format) {
    MEDIA_LOG_I("VDecCallback::OnOutputFormatChanged");
}

void VDecCallback::OnInputBufferAvailable(uint32_t index,
                                          std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) {
    std::unique_lock<std::mutex> lock(signal_->inMutex_);
    signal_->inQueue_.push(index);
    signal_->inBufferQueue_.push(buffer);
    signal_->inCond_.notify_all();
}

void VDecCallback::OnOutputBufferAvailable(uint32_t index, MediaAVCodec::AVCodecBufferInfo info,
                                           MediaAVCodec::AVCodecBufferFlag flag, std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) {
    MEDIA_LOG_I("VDecCallback::OnOutputBufferAvailable index" PUBLIC_LOG_U32, index);
    (void)info;
    (void)flag;
    std::unique_lock<std::mutex> lock(signal_->outMutex_);
    signal_->outQueue_.push(index);
    signal_->outBufferQueue_.push(buffer);
    signal_->infoQueue_.push(info);
    signal_->flagQueue_.push(flag);
    signal_->outCond_.notify_all();
}

static AutoRegisterFilter<VideoCodecDecoderFilter> g_registerVideoCodecDecoderFilter("builtin.player.videocodecdecoder",
                                                                                     [](const std::string& name) { return CreateCodecFilter(name, FilterCodecMode::VIDEO_CODEC_DECODER); });
VideoCodecDecoderFilter::VideoCodecDecoderFilter(const std::string& name, std::shared_ptr<AsyncMode> codecMode)
        : CodecFilterBase(name)
{
    MEDIA_LOG_I("video codec decoder ctor called");
    filterType_ = FilterType::VIDEO_DECODER;
    bufferMetaType_ = Plugin::BufferMetaType::VIDEO;
}

VideoCodecDecoderFilter::~VideoCodecDecoderFilter()
{
    Release();
    MEDIA_LOG_D("video codec decoder dtor called");
}

ErrorCode VideoCodecDecoderFilter::Prepare()
{
    MEDIA_LOG_I("video codec decoder prepare called.");
    if (!filterInBufQue_) {
        filterInBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("asyncFilterInBufQue", DEFAULT_IN_BUFFER_POOL_SIZE);
    } else {
        filterInBufQue_->SetActive(true);
    }
    return CodecFilterBase::Prepare();
}

bool VideoCodecDecoderFilter::Negotiate(const std::string& inPort,
                                        const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                                        Plugin::Capability& negotiatedCap,
                                        const Plugin::Meta& upstreamParams,
                                        Plugin::Meta& downstreamParams)
{
    // MEDIA_MIME_VIDEO_H264 == upstreamCap->mime.c_str()
    MEDIA_LOG_D("video codec decoder negotiate end");
    return true;
}

ErrorCode VideoCodecDecoderFilter::SetVideoSurface(sptr<Surface> surface)
{
    if (!surface) {
        MEDIA_LOG_W("surface is null");
        return ErrorCode::ERROR_INVALID_PARAMETER_VALUE;
    }
    surface_ = surface;
    MEDIA_LOG_D("save surface success");
    return ErrorCode::SUCCESS;
}

ErrorCode VideoCodecDecoderFilter::SetUri(std::string &uri)
{
    uri_ = uri;
    MEDIA_LOG_D("save uri success");
    return ErrorCode::SUCCESS;
}

bool VideoCodecDecoderFilter::Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta,
                                        Plugin::Meta& upstreamParams, Plugin::Meta& downstreamParams)
{
    MEDIA_LOG_I("VideoCodecDecoderFilter Configure Enter ");
    std::string mimeName;
    upstreamMeta->Get<Plugin::Tag::MIME>(mimeName);
    MEDIA_LOG_I("VideoCodecDecoderFilter Configure mime name " PUBLIC_LOG_S, mimeName.c_str());
    if (!videoDec_) {
        videoDec_ = MediaAVCodec::VideoDecoderFactory::CreateByMime(mimeName);
    }
    FALSE_RETURN_V(videoDec_ != nullptr, false);
    signal_ = std::make_shared<VDecSignal>();
    cb_ = std::make_unique<VDecCallback>(signal_);
    FALSE_RETURN_V(cb_ != nullptr, false);
    videoDec_->SetCallback(cb_);
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    uint32_t vdecWidth;
    uint32_t vdecHeight;
    FALSE_RETURN_V(upstreamMeta->Get<Plugin::Tag::VIDEO_WIDTH>(vdecWidth), 0);
    FALSE_RETURN_V(upstreamMeta->Get<Plugin::Tag::VIDEO_HEIGHT>(vdecHeight), 0);

    MediaAVCodec::Format format;

    format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_PIXEL_FORMAT, MediaAVCodec::VideoPixelFormat::RGBA);
    // format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, vdecWidth);
    format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, videoWidth);
    // format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, vdecHeight);
    format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, videoHeight);
    MEDIA_LOG_I("receive upstream pixel format RGBA, videoWidth " PUBLIC_LOG_D32 " videoHeight " PUBLIC_LOG_D32, videoWidth, videoHeight);
    videoDec_->Configure(format);
    if (surface_) {
        videoDec_->SetOutputSurface(surface_); //has to do before prepare
    }
    videoDec_->Prepare();
    state_ = FilterState::READY;
    OnEvent({name_, EventType::EVENT_READY});
    MEDIA_LOG_I("VideoCodecDecoderFilter send EVENT_READY");
    ConfigureDemuxer();
    return true;
}

ErrorCode VideoCodecDecoderFilter::Start()
{
    MEDIA_LOG_I("VideoCodecDecoderFilter Start");
    isRunning_.store(true);
    inputLoop_ = std::make_unique<std::thread>(&VideoCodecDecoderFilter::InputFunc, this);
    outputLoop_ = std::make_unique<std::thread>(&VideoCodecDecoderFilter::OutputFunc, this);
    videoDec_->Start();

    return CodecFilterBase::Start();
}

ErrorCode VideoCodecDecoderFilter::Stop()
{
    MEDIA_LOG_D("video codec decoder stop start.");
    isRunning_.store(false);

    if (inputLoop_ != nullptr && inputLoop_->joinable()) {
        std::unique_lock<std::mutex> lock(signal_->inMutex_);
        signal_->inQueue_.push(0);
        signal_->inCond_.notify_all();
        lock.unlock();
        inputLoop_->join();
        inputLoop_.reset();
    }
    if (filterInBufQue_) {
        filterInBufQue_->SetActive(false);
    }

    if (outputLoop_ != nullptr && outputLoop_->joinable()) {
        std::unique_lock<std::mutex> lock(signal_->outMutex_);
        signal_->outQueue_.push(0);
        signal_->outCond_.notify_all();
        lock.unlock();
        outputLoop_->join();
        outputLoop_.reset();
    }
    FAIL_RETURN(CodecFilterBase::Stop());
    MEDIA_LOG_D("video codec decoder stop end.");
    if (videoDec_) {
        videoDec_->Stop();
    }
    return ErrorCode::SUCCESS;
}

ErrorCode VideoCodecDecoderFilter::Release() {
    if (filterInBufQue_) { // 先停止线程 然后释放bufferQ 如果顺序反过来 可能导致线程访问已经释放的锁
        filterInBufQue_->SetActive(false);
        filterInBufQue_.reset();
    }
    if (videoDec_) {
        videoDec_->Release();
    }
    return ErrorCode::SUCCESS;
}

void VideoCodecDecoderFilter::FlushStart()
{
    MEDIA_LOG_I("video codec decoder FlushStart entered.");
    if (filterInBufQue_) {
        filterInBufQue_->SetActive(false);
    }
    if (videoDec_) {
        videoDec_->Flush();
    }
    // CodecFilterBase::FlushStart();
}

void VideoCodecDecoderFilter::FlushEnd()
{
    if (filterInBufQue_) {
        filterInBufQue_->SetActive(true);
    }
    MEDIA_LOG_I("video codec decoder FlushEnd entered.");
    // CodecFilterBase::FlushEnd();
}

ErrorCode VideoCodecDecoderFilter::ConfigureDemuxer()
{
    MEDIA_LOG_I("video codec decoder ConfigureDemuxer uri " PUBLIC_LOG_S, uri_.c_str());
    std::string filePath = "/data/test/media/h264_aac.mp4";
    int32_t fd = open(filePath.c_str(), O_RDONLY);
    if (fd < 0) {
        MEDIA_LOG_I("video codec decoder ConfigureDemuxer open file failed " PUBLIC_LOG_S, filePath.c_str());
        return ErrorCode::SUCCESS;
    }
    size_t fileSize = 0;
    if (!filePath.empty()) {
        struct stat fileStatus {};
        if (stat(filePath.c_str(), &fileStatus) == 0) {
            fileSize = static_cast<size_t>(fileStatus.st_size);
        }
    }
    MEDIA_LOG_I("video codec decoder ConfigureDemuxer uri " PUBLIC_LOG_S, filePath.c_str());
    avsource_ = MediaAVCodec::AVSourceFactory::CreateWithFD(fd, 0, fileSize);
    FALSE_RETURN_V(avsource_ != nullptr, ErrorCode::ERROR_NULL_POINTER);
    demuxer_ = MediaAVCodec::AVDemuxerFactory::CreateWithSource(avsource_);
    FALSE_RETURN_V(demuxer_ != nullptr, ErrorCode::ERROR_NULL_POINTER);
    MediaAVCodec::Format sourceFormat;
    avsource_->GetSourceFormat(sourceFormat);
    int32_t trackCnt = 0;
    int64_t duration = 0;
    sourceFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_COUNT, trackCnt);
    sourceFormat.GetLongValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_DURATION, duration);
    for (size_t trackIndex = 0; trackIndex < trackCnt; ++trackIndex) {
        demuxer_->SelectTrackByID(trackIndex); //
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
            MEDIA_LOG_I("video codec decoder width " PUBLIC_LOG_D32 " height " PUBLIC_LOG_D32, videoWidth, videoHeight);
        }
    }
    return ErrorCode::SUCCESS;
}

ErrorCode VideoCodecDecoderFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
{
    MEDIA_LOG_DD("PushData, push this data from port " PUBLIC_LOG_S, inPort.c_str());
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED && state_ != FilterState::RUNNING) {
        MEDIA_LOG_W("pushing data to decoder when state is " PUBLIC_LOG_D32, static_cast<int>(state_.load()));
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    if (buffer != nullptr) {
        filterInBufQue_->Push(buffer);
    } else {
        MEDIA_LOG_DD("PushData buffer = nullptr.");
        OSAL::SleepFor(DEFAULT_TRY_DECODE_TIME);
    }
    return ErrorCode::SUCCESS;
}

void VideoCodecDecoderFilter::HandleInputEOS(const uint32_t &index)
{
    MediaAVCodec::AVCodecBufferInfo attr;
    MediaAVCodec::AVCodecBufferFlag flag;
    attr.presentationTimeUs = 0;
    attr.size = 0;
    attr.offset = 0;
    flag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_EOS;
    (void)videoDec_->QueueInputBuffer(index, attr, flag);
}

/*int32_t VideoCodecDecoderFilter::HandleNormalInput(const uint32_t &index, const int64_t &pts, const size_t &size, MediaAVCodec::AVCodecBufferFlag flag)
{
MediaAVCodec::AVCodecBufferInfo attr;
attr.presentationTimeUs = pts;
attr.size = size;
attr.offset = 0;
flag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_NONE;
auto result = videoDec_->QueueInputBuffer(index, attr, flag);
MEDIA_LOG_I("QueueInputBuffer index = " PUBLIC_LOG_U32 " size = " PUBLIC_LOG_D32, index, size);
return result;
}*/

void VideoCodecDecoderFilter::InputFunc()
{
    demuxer_->SelectTrackByID(videoTrackIndex);
    while (true) {
        if (!isRunning_.load()) {
            MEDIA_LOG_I("Input !isRunning_.load()");
            break;
        }
        std::unique_lock<std::mutex> lock(signal_->inMutex_);
        signal_->inCond_.wait(lock, [this]() { return signal_->inQueue_.size() > 0; });
        if (!isRunning_.load()) {
            MEDIA_LOG_I("Input !isRunning_.load()");
            break;
        }
        uint32_t index = signal_->inQueue_.front();
        std::shared_ptr<MediaAVCodec::AVSharedMemory> memory = signal_->inBufferQueue_.front();
        lock.unlock();
        if (memory == nullptr) {
            isRunning_.store(false);
            MEDIA_LOG_I("InputBuffer buffer = nullptr.");
            continue;
        }
        MediaAVCodec::AVCodecBufferInfo memoryInfo;
        MediaAVCodec::AVCodecBufferFlag memoryFlag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_NONE;
        demuxer_->ReadSample(videoTrackIndex, memory, memoryInfo, memoryFlag);
        if (memoryFlag == MediaAVCodec::AVCODEC_BUFFER_FLAG_EOS) {
            MEDIA_LOG_I("Handle frame receive EOS, pause async.");
            HandleInputEOS(index);
            break;
        }
        auto result = videoDec_->QueueInputBuffer(index, memoryInfo, memoryFlag);
        MEDIA_LOG_I("QueueInputBuffer index = " PUBLIC_LOG_U32 " size = " PUBLIC_LOG_D32, index, memoryInfo.size);
        /*auto inputBuffer = filterInBufQue_->Pop();
        if (inputBuffer == nullptr) {
            MEDIA_LOG_I("filterInBufQue_ Pop buffer = nullptr.");
        }
        if (inputBuffer->flag & BUFFER_FLAG_EOS) {
            MEDIA_LOG_I("Handle frame receive EOS, pause async.");
            HandleInputEOS(index);
            break;
        }
        MEDIA_LOG_I("memcpy_s buffer size " PUBLIC_LOG_U32 "inputBuffer GetMemory Size " PUBLIC_LOG_U32, buffer->GetSize(), inputBuffer->GetMemory()->GetSize());
        if (memcpy_s(buffer->GetBase(), buffer->GetSize(), inputBuffer->GetMemory()->GetReadOnlyData(), inputBuffer->GetMemory()->GetSize()) != EOK) {
            MEDIA_LOG_I("Fatal: memcpy fail");
            break;
        }
        const uint8_t *bufferBase = buffer->GetBase();
        MediaAVCodec::AVCodecBufferFlag flags;
        if ((bufferBase[START_CODE_SIZE] & H264_NALU_TYPE) == SPS || (bufferBase[START_CODE_SIZE] & H264_NALU_TYPE) == PPS ||
            (bufferBase[0] & H264_NALU_TYPE) == SPS || (bufferBase[0] & H264_NALU_TYPE) == PPS) {
            MEDIA_LOG_I("flag == codec_data");
            flags = MediaAVCodec::AVCODEC_BUFFER_FLAG_CODEC_DATA;
        } else {
            flags = MediaAVCodec::AVCODEC_BUFFER_FLAG_NONE;
        }
        MediaAVCodec::AVCodecBufferInfo attr;
        attr.presentationTimeUs = inputBuffer->pts;
        attr.size = inputBuffer->GetMemory()->GetSize();
        attr.offset = 0;
        auto result = videoDec_->QueueInputBuffer(index, attr, flags);
        MEDIA_LOG_I("QueueInputBuffer index = " PUBLIC_LOG_U32 " size = " PUBLIC_LOG_D32, index, attr.size);*/
        //auto result = HandleNormalInput(index, inputBuffer->pts, inputBuffer->GetMemory()->GetSize(), flags);
        if (result != 0) {
            MEDIA_LOG_I("QueueInputBuffer error.");
            isRunning_ = false;
            break;
        }
        lock.lock();
        signal_->inQueue_.pop();
        signal_->inBufferQueue_.pop();
    }
}

void VideoCodecDecoderFilter::OutputFunc()
{
    while (true) {
        if (!isRunning_.load()) {
            break;
        }
        MEDIA_LOG_I("OutputFunc");
        std::unique_lock<std::mutex> lock(signal_->outMutex_);
        signal_->outCond_.wait(lock, [this]() { return signal_->outQueue_.size() > 0; });
        if (!isRunning_.load()) {
            break;
        }

        uint32_t index = signal_->outQueue_.front();

        auto flag = signal_->flagQueue_.front();
        auto buffer = signal_->outBufferQueue_.front();
        lock.unlock();
        if (flag == MediaAVCodec::AVCODEC_BUFFER_FLAG_EOS) {
            isRunning_.store(false);
        }
        MEDIA_LOG_I("RenderOutputBuffer");
        if (videoDec_->ReleaseOutputBuffer(index, true) != 0) {
            MEDIA_LOG_I("Fatal: RenderOutputBuffer fail");
            break;
        }
        lock.lock();
        signal_->outQueue_.pop();
        signal_->infoQueue_.pop();
        signal_->flagQueue_.pop();
        signal_->outBufferQueue_.pop();
    }
}

void VideoCodecDecoderFilter::OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input)
{
    MEDIA_LOG_DD("VideoDecoderFilter::OnInputBufferDone");
}

void VideoCodecDecoderFilter::OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output)
{
    MEDIA_LOG_DD("VideoDecoderFilter::OnOutputBufferDone");
}

} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif
