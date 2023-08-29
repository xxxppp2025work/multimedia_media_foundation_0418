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

#define HST_LOG_TAG "AudioCodecDecoderFilter"

#include <format.h>
#include <media_description.h>
#include "avcodec_common.h"
#include "avcodec_audio_decoder.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "foundation/osal/utils/util.h"
#include "foundation/utils/steady_clock.h"
#include "pipeline/filters/codec/audio_decoder/audio_codec_decoder_filter.h"
#include "pipeline/factory/filter_factory.h"
#include "pipeline/filters/codec/codec_filter_factory.h"
#include "plugin/common/share_allocator.h"

namespace {
constexpr uint32_t DEFAULT_TRY_DECODE_TIME = 20;
const uint32_t DEFAULT_IN_BUFFER_POOL_SIZE = 8;
}

namespace OHOS {
namespace Media {
namespace Pipeline {
class ADecSignal {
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

class ADecCallback : public MediaAVCodec::AVCodecCallback, public NoCopyable {
public:
    explicit ADecCallback(std::shared_ptr<ADecSignal> signal);
    virtual ~ADecCallback() = default;

    void OnError(MediaAVCodec::AVCodecErrorType errorType, int32_t errorCode) override;
    void OnOutputFormatChanged(const MediaAVCodec::Format &format) override;
    void OnInputBufferAvailable(uint32_t index, std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) override;
    void OnOutputBufferAvailable(uint32_t index, MediaAVCodec::AVCodecBufferInfo info, MediaAVCodec::AVCodecBufferFlag flag,
                                 std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) override;

private:
    std::shared_ptr<ADecSignal> signal_;
};

ADecCallback::ADecCallback(std::shared_ptr<ADecSignal> signal) : signal_(signal)  {}

void ADecCallback::OnError(MediaAVCodec::AVCodecErrorType errorType, int32_t errorCode) {
    MEDIA_LOG_I("ADecCallback::OnError");
}

void ADecCallback::OnOutputFormatChanged(const MediaAVCodec::Format &format) {
    MEDIA_LOG_I("ADecCallback::OnOutputFormatChanged");
}

void ADecCallback::OnInputBufferAvailable(uint32_t index,
                                          std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) {
    MEDIA_LOG_I("ADecCallback::OnInputBufferAvailable index" PUBLIC_LOG_U32, index);
    std::unique_lock<std::mutex> lock(signal_->inMutex_);
    signal_->inQueue_.push(index);
    signal_->inBufferQueue_.push(buffer);
    signal_->inCond_.notify_all();
}

void ADecCallback::OnOutputBufferAvailable(uint32_t index, MediaAVCodec::AVCodecBufferInfo info,
                                           MediaAVCodec::AVCodecBufferFlag flag, std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer) {
    MEDIA_LOG_I("ADecCallback::OnOutputBufferAvailable index" PUBLIC_LOG_U32, index);
    (void)info;
    (void)flag;
    std::unique_lock<std::mutex> lock(signal_->outMutex_);
    signal_->outQueue_.push(index);
    signal_->outBufferQueue_.push(buffer);
    signal_->infoQueue_.push(info);
    signal_->flagQueue_.push(flag);
    signal_->outCond_.notify_all();
}

static AutoRegisterFilter<AudioCodecDecoderFilter> g_registerAudioCodecDecoderFilter("builtin.player.audiocodecdecoder",
                                                                                     [](const std::string& name) { return CreateCodecFilter(name, FilterCodecMode::AUDIO_CODEC_DECODER); });
AudioCodecDecoderFilter::AudioCodecDecoderFilter(const std::string& name, std::shared_ptr<AsyncMode> codecMode)
        : CodecFilterBase(name)
{
    MEDIA_LOG_I("audio codec decoder ctor called");
    filterType_ = FilterType::AUDIO_DECODER;
    bufferMetaType_ = Plugin::BufferMetaType::AUDIO;
}

AudioCodecDecoderFilter::~AudioCodecDecoderFilter()
{
    Release();
    MEDIA_LOG_D("audio codec decoder dtor called");
}

ErrorCode AudioCodecDecoderFilter::Prepare()
{
    MEDIA_LOG_I("audio codec decoder prepare called.");
    if (!filterInBufQue_) {
        filterInBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("asyncFilterInBufQue", DEFAULT_IN_BUFFER_POOL_SIZE);
    } else {
        filterInBufQue_->SetActive(true);
    }
    return CodecFilterBase::Prepare();
}

bool AudioCodecDecoderFilter::Negotiate(const std::string& inPort,
                                        const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                                        Plugin::Capability& negotiatedCap,
                                        const Plugin::Meta& upstreamParams,
                                        Plugin::Meta& downstreamParams)
{
    // MEDIA_MIME_audio_H264 == upstreamCap->mime.c_str()
    MEDIA_LOG_D("audio codec decoder negotiate end");
    return true;
}

bool AudioCodecDecoderFilter::Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta,
                                        Plugin::Meta& upstreamParams, Plugin::Meta& downstreamParams)
{
    MEDIA_LOG_I("AudioCodecDecoderFilter Configure Enter ");
    std::string mimeName;
    upstreamMeta->Get<Plugin::Tag::MIME>(mimeName);
    MEDIA_LOG_I("VideoCodecDecoderFilter Configure mime name " PUBLIC_LOG_S, mimeName.c_str());
    if (!audioDec_) {
        audioDec_ = MediaAVCodec::AudioDecoderFactory::CreateByMime(mimeName);
    }
    FALSE_RETURN_V(audioDec_ != nullptr, false);
    signal_ = std::make_shared<ADecSignal>();
    cb_ = std::make_unique<ADecCallback>(signal_);
    FALSE_RETURN_V(cb_ != nullptr, false);
    audioDec_->SetCallback(cb_);
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    MediaAVCodec::Format format;
    uint32_t channelCount;
    uint32_t sampleRate;
    int64_t bitrate;
    FALSE_RETURN_V(upstreamMeta->Get<Plugin::Tag::AUDIO_CHANNELS>(channelCount), 0);
    FALSE_RETURN_V(upstreamMeta->Get<Plugin::Tag::AUDIO_SAMPLE_RATE>(sampleRate), 0);
    FALSE_RETURN_V(upstreamMeta->Get<Plugin::Tag::MEDIA_BITRATE>(bitrate), 0);
    format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT, channelCount);
    format.PutIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE, sampleRate);
    format.PutLongValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE, bitrate);

    audioDec_->Configure(format);
    audioDec_->Prepare();
    state_ = FilterState::READY;
    OnEvent({name_, EventType::EVENT_READY});
    MEDIA_LOG_I("AudioCodecDecoderFilter send EVENT_READY");
    return true;
}

ErrorCode AudioCodecDecoderFilter::Start()
{
    MEDIA_LOG_I("AudioCodecDecoderFilter Start");
    isRunning_.store(true);
    inputLoop_ = std::make_unique<std::thread>(&AudioCodecDecoderFilter::InputFunc, this);
    outputLoop_ = std::make_unique<std::thread>(&AudioCodecDecoderFilter::OutputFunc, this);
    audioDec_->Start();

    return CodecFilterBase::Start();
}

ErrorCode AudioCodecDecoderFilter::Stop()
{
    MEDIA_LOG_D("audio codec decoder stop start.");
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
    MEDIA_LOG_D("audio codec decoder stop end.");
    if (audioDec_) {
        audioDec_->Stop();
    }
    return ErrorCode::SUCCESS;
}

ErrorCode AudioCodecDecoderFilter::Release() {
    if (filterInBufQue_) { // 先停止线程 然后释放bufferQ 如果顺序反过来 可能导致线程访问已经释放的锁
        filterInBufQue_->SetActive(false);
        filterInBufQue_.reset();
    }
    if (audioDec_) {
        audioDec_->Release();
    }
    return ErrorCode::SUCCESS;
}

void AudioCodecDecoderFilter::FlushStart()
{
    MEDIA_LOG_I("audio codec decoder FlushStart entered.");
    if (filterInBufQue_) {
        filterInBufQue_->SetActive(false);
    }
    if (audioDec_) {
        audioDec_->Flush();
    }
    // CodecFilterBase::FlushStart();
}

void AudioCodecDecoderFilter::FlushEnd()
{
    if (filterInBufQue_) {
        filterInBufQue_->SetActive(true);
    }
    MEDIA_LOG_I("audio codec decoder FlushEnd entered.");
    // CodecFilterBase::FlushEnd();
}

ErrorCode AudioCodecDecoderFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
{
    MEDIA_LOG_I("PushData, push this data from port " PUBLIC_LOG_S, inPort.c_str());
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

void AudioCodecDecoderFilter::HandleInputEOS(const uint32_t &index)
{
    MediaAVCodec::AVCodecBufferInfo attr;
    MediaAVCodec::AVCodecBufferFlag flag;
    attr.presentationTimeUs = 0;
    attr.size = 0;
    attr.offset = 0;
    flag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_EOS;
    (void)audioDec_->QueueInputBuffer(index, attr, flag);
    std::cout << "end buffer" << std::endl;
}

int32_t AudioCodecDecoderFilter::HandleNormalInput(const uint32_t &index, const int64_t &pts, const size_t &size)
{
    MediaAVCodec::AVCodecBufferInfo attr;
    MediaAVCodec::AVCodecBufferFlag flag;
    attr.presentationTimeUs = pts;
    attr.size = size;
    attr.offset = 0;
    flag = MediaAVCodec::AVCodecBufferFlag::AVCODEC_BUFFER_FLAG_NONE;
    auto result = audioDec_->QueueInputBuffer(index, attr, flag);
    return result;
}

void AudioCodecDecoderFilter::InputFunc()
{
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
        std::shared_ptr<MediaAVCodec::AVSharedMemory> buffer = signal_->inBufferQueue_.front();
        lock.unlock();
        if (buffer == nullptr) {
            isRunning_.store(false);
            MEDIA_LOG_I("InputBuffer buffer = nullptr.");
            continue;
        }
        auto inputBuffer = filterInBufQue_->Pop();
        if (inputBuffer == nullptr) {
            MEDIA_LOG_I("filterInBufQue_ Pop buffer = nullptr.");
        }
        if (inputBuffer->flag & BUFFER_FLAG_EOS) {
            MEDIA_LOG_I("Handle frame receive EOS, pause async.");
            HandleInputEOS(index);
            break;
        }
        MEDIA_LOG_I("memcpy_s buffer size " PUBLIC_LOG_U32 "inputBuffer GetMemoryCount " PUBLIC_LOG_U32, buffer->GetSize(), inputBuffer->GetMemory()->GetSize());
        if (memcpy_s(buffer->GetBase(), buffer->GetSize(), inputBuffer->GetMemory()->GetReadOnlyData(), inputBuffer->GetMemory()->GetSize()) != EOK) {
            MEDIA_LOG_I("Fatal: memcpy fail");
            break;
        }
        auto result = HandleNormalInput(index, inputBuffer->pts, inputBuffer->GetMemoryCount());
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

void AudioCodecDecoderFilter::OutputFunc()
{
    while (true) {
        if (!isRunning_.load()) {
            break;
        }

        std::unique_lock<std::mutex> lock(signal_->outMutex_);
        signal_->outCond_.wait(lock, [this]() { return signal_->outQueue_.size() > 0; });
        if (!isRunning_.load()) {
            break;
        }

        uint32_t index = signal_->outQueue_.front();
        auto flag = signal_->flagQueue_.front();
        auto memoryInfo = signal_->infoQueue_.front();
        auto memory = signal_->outBufferQueue_.front();
        lock.unlock();
        if (flag == MediaAVCodec::AVCODEC_BUFFER_FLAG_EOS) {
            isRunning_.store(false);
            break;
        }
        MEDIA_LOG_I("outport pushBuffer");
        AVBufferPtr buffer = std::make_shared<AVBuffer>();
        buffer->AllocMemory(nullptr, memoryInfo.size);
        auto allocator = std::make_shared<Plugin::ShareAllocator>(Plugin::ShareMemType::READ_WRITE_TYPE);
        auto data = buffer->AllocMemory(allocator, memoryInfo.size);
        if (data) {
            size_t writeSize = data->Write(memory->GetBase(), memoryInfo.size);
            FALSE_LOG_MSG(writeSize == static_cast<size_t>(memoryInfo.size), "Copy data failed.");
        }
        auto oPort = outPorts_[0];
        if (oPort->GetWorkMode() == WorkMode::PUSH) {
            //DUMP_BUFFER2LOG("AsyncMode PushData to Sink", buffer, -1);
            oPort->PushData(buffer, -1);
        } else {
            MEDIA_LOG_W("decoder out port works in pull mode");
        }
        if (flag & BUFFER_FLAG_EOS) {
            MEDIA_LOG_D("Finish frame receive EOS, pause async.");
        }

        if (audioDec_->ReleaseOutputBuffer(index) != 0) {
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

void AudioCodecDecoderFilter::OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input)
{
    MEDIA_LOG_DD("audioDecoderFilter::OnInputBufferDone");
}

void AudioCodecDecoderFilter::OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output)
{
    MEDIA_LOG_DD("audioDecoderFilter::OnOutputBufferDone");
}

} // namespace Pipeline
} // namespace Media
} // namespace OHOS
