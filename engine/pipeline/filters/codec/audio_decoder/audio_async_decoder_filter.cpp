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

#define HST_LOG_TAG "AudioAsyncDecoderFilter"

#include "audio_async_decoder_filter.h"
#include "osal/utils/util.h"
#include "common/plugin_utils.h"
#include "factory/filter_factory.h"
#include "filters/common/dump_buffer.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "osal/utils/util.h"
#include "utils/steady_clock.h"

namespace {
constexpr int32_t DEFAULT_IN_BUFFER_POOL_SIZE = 5;
constexpr int32_t DEFAULT_OUT_BUFFER_POOL_SIZE = 5;
constexpr int32_t MAX_OUT_DECODED_DATA_SIZE_PER_FRAME = 20 * 1024; // 20kB
constexpr int32_t RETRY_TIMES = 3;
constexpr uint32_t DEFAULT_TRY_DECODE_TIME = 10;

uint32_t CalculateBufferSize(const std::shared_ptr<const OHOS::Media::Plugin::Meta> &meta)
{
    using namespace OHOS::Media;
    uint32_t samplesPerFrame;
    if (!meta->GetUint32(Plugin::MetaID::AUDIO_SAMPLE_PER_FRAME, samplesPerFrame)) {
        return 0;
    }
    uint32_t channels;
    if (!meta->GetUint32(Plugin::MetaID::AUDIO_CHANNELS, channels)) {
        return 0;
    }
    Plugin::AudioSampleFormat format;
    if (!meta->GetData<Plugin::AudioSampleFormat>(Plugin::MetaID::AUDIO_SAMPLE_FORMAT, format)) {
        return 0;
    }
    return Pipeline::GetBytesPerSample(format) * samplesPerFrame * channels;
}
};

namespace OHOS {
namespace Media {
namespace Pipeline {
static AutoRegisterFilter<AudioAsyncDecoderFilter> g_registerFilterHelper("builtin.player.audiodecoder");

AudioAsyncDecoderFilter::AudioAsyncDecoderFilter(const std::string &name): AsyncCodecFilter(name)
{
    filterType_ = FilterType::AUDIO_DECODER;
    MEDIA_LOG_D("audio async codec ctor called");
}

AudioAsyncDecoderFilter::~AudioAsyncDecoderFilter()
{
    MEDIA_LOG_D("audio async codec dtor called");
}

ErrorCode AudioAsyncDecoderFilter::Prepare()
{
    MEDIA_LOG_D("audio async decoder prepare called");
    if (!outBufQue_) {
        outBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("adecOutBuffQueue",
                                                                   DEFAULT_OUT_BUFFER_POOL_SIZE);
    } else {
        outBufQue_->SetActive(true);
    }
    if (!inBufQue_) {
        inBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("adecFilterInBufQue",
                                                                  DEFAULT_IN_BUFFER_POOL_SIZE);
    } else {
        inBufQue_->SetActive(true);
    }
    auto err = AsyncCodecFilter::Prepare();
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(err, "Audio async prepare error because of async codec prepare error");
    return ErrorCode::SUCCESS;
}

bool AudioAsyncDecoderFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta)
{
    PROFILE_BEGIN("async codec configure begin");
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    FALSE_RET_V_MSG_E(plugin_ != nullptr && pluginInfo_ != nullptr, false,
                      "can't configure decoder when no plugin available");

    auto thisMeta = std::make_shared<Plugin::Meta>();
    FALSE_RET_V_MSG_E(MergeMetaWithCapability(*upstreamMeta, capNegWithDownstream_, *thisMeta), false,
                      "can't configure decoder plugin since meta is not compatible with negotiated caps");
    auto targetOutPort = GetRouteOutPort(inPort);
    FALSE_RET_V_MSG_E(targetOutPort != nullptr, false, "encoder out port is not found");
    FALSE_RET_V_MSG_E(targetOutPort->Configure(thisMeta), false, "fail to configure downstream");
    auto err = ConfigureToStartPluginLocked(thisMeta);
    if (err != ErrorCode::SUCCESS) {
        MEDIA_LOG_E("decoder configure error");
        OnEvent({name_, EventType::EVENT_ERROR, err});
        return false;
    }
    if (handleFrameTask_) {
        handleFrameTask_->Start();
    }
    if (pushTask_) {
        pushTask_->Start();
    }
    state_ = FilterState::READY;
    OnEvent({name_, EventType::EVENT_READY, err});
    MEDIA_LOG_I("decoder send EVENT_READY");
    PROFILE_END("decoder configure end");
    return true;
}

ErrorCode AudioAsyncDecoderFilter::ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta)
{
    MEDIA_LOG_D("audio decoder configure called");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigPluginWithMeta(*plugin_, *meta), "configure decoder plugin error");
	RETURN_ERR_MESSAGE_LOG_IF_FAIL(AllocateOutputBuffers(meta), "Alloc output buffers fail");
	RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigurePlugin(), "Config plugin fail");
    return ErrorCode::SUCCESS;
}

ErrorCode AudioAsyncDecoderFilter::AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta)
{
    uint32_t bufferCnt = 0;
    if (GetPluginParameterLocked(Tag::REQUIRED_OUT_BUFFER_CNT, bufferCnt) != ErrorCode::SUCCESS) {
        bufferCnt = DEFAULT_OUT_BUFFER_POOL_SIZE;
    }

    // 每次重新创建bufferPool
    outBufPool_ = std::make_shared<BufferPool<AVBuffer>>(bufferCnt);
    auto bufferSize = CalculateBufferSize(meta);
    if (bufferSize == 0) {
        bufferSize = MAX_OUT_DECODED_DATA_SIZE_PER_FRAME;
    }
    std::shared_ptr<Allocator> outAllocator = DecideOutPutAllocator();
    if (outAllocator == nullptr) {
        MEDIA_LOG_I("plugin doest not support out allocator, using framework allocator");
        outBufPool_->Init(bufferSize);
    } else {
        MEDIA_LOG_I("using plugin output allocator");
        for (size_t cnt = 0; cnt < bufferCnt; cnt++) {
            auto buf = CppExt::make_unique<AVBuffer>();
            buf->AllocMemory(outAllocator, bufferSize);
            outBufPool_->Append(std::move(buf));
        }
    }
    return ErrorCode::SUCCESS;
}

void AudioAsyncDecoderFilter::HandleOneFrame(const std::shared_ptr<AVBuffer>& data)
{
    MEDIA_LOG_D("HandleOneFrame called");
    Plugin::Status status = Plugin::Status::OK;
    int32_t retryCnt = 0;
    do {
        status = plugin_->QueueInputBuffer(data, 0);
        if (status == Plugin::Status::OK) {
            break;
        }
        if (status == Plugin::Status::ERROR_TIMED_OUT) {
            MEDIA_LOG_I("queue input buffer timeout, will retry");
        }
        retryCnt++;
        if (retryCnt <= RETRY_TIMES) {
            OSAL::SleepFor(DEFAULT_TRY_DECODE_TIME);
        } else {
            break;
        }
        MEDIA_LOG_D("Send data to plugin error: " PUBLIC_LOG "d", ret);
    } while (true);
    MEDIA_LOG_D("HandleOneFrame finished");
}
} // Pipeline
} // Media
} // OHOS