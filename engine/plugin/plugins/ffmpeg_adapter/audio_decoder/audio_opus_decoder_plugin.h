/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#ifndef HISTREAMER_AUDIO_OPUS_DECODER_PLUGIN_H
#define HISTREAMER_AUDIO_OPUS_DECODER_PLUGIN_H

#include <map>

#include "foundation/utils/blocking_queue.h"
#include "native_avcodec_audioencoder.h"
#include "plugin/interface/codec_plugin.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "libavcodec/avcodec.h"
#ifdef __cplusplus
};
#endif

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
class ADecSignal {
public:
    std::mutex inMutex_;
    std::mutex outMutex_;
    std::mutex startMutex_;
    std::condition_variable inCond_;
    std::condition_variable outCond_;
    std::condition_variable startCond_;
    std::queue<uint32_t> inQueue_;
    std::queue<uint32_t> outQueue_;
    std::queue<OH_AVMemory *> inBufferQueue_;
    std::queue<OH_AVMemory *> outBufferQueue_;
    std::queue<OH_AVCodecBufferAttr> attrQueue_;
};

class AudioOpusDecoderPlugin : public CodecPlugin {
public:
    explicit AudioOpusDecoderPlugin(std::string name);

    ~AudioOpusDecoderPlugin() override;

    Status Init() override;

    Status Deinit() override;

    Status Prepare() override;

    Status Reset() override;

    Status Start() override;

    Status Stop() override;

    Status GetParameter(Tag tag, ValueType &value) override;

    Status SetParameter(Tag tag, const ValueType &value) override;

    std::shared_ptr<Allocator> GetAllocator() override;

    Status SetCallback(Callback *cb) override
    {
        return Status::OK;
    }

    Status QueueInputBuffer(const std::shared_ptr<Buffer> &inputBuffer, int32_t timeoutMs) override;

    Status QueueOutputBuffer(const std::shared_ptr<Buffer> &outputBuffer, int32_t timeoutMs) override;

    Status Flush() override;

    Status SetDataCallback(DataCallback *dataCallback) override
    {
        dataCallback_ = dataCallback;
        return Status::OK;
    }

private:
    Status ResetLocked();

    Status DeInitLocked();

    Status SendBufferLocked(const std::shared_ptr<Buffer> &inputBuffer);

    Status ReceiveBuffer();

    Status ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo);

    Status SendOutputBuffer();

    int32_t Configure(OH_AVFormat *format);

    int32_t HandleNormalInput(const uint32_t &index, const int64_t pts, const size_t size);

    mutable OSAL::Mutex parameterMutex_{};
    mutable OSAL::Mutex avMutex_{};
    mutable OSAL::Mutex bufferMetaMutex_{};

    std::map<Tag, ValueType> audioParameter_{};
    std::shared_ptr<Buffer> outBuffer_{ nullptr };
    std::shared_ptr<BufferMeta> bufferMeta_{ nullptr };
    DataCallback *dataCallback_{ nullptr };

    OH_AVCodec *avCodec_ = nullptr;
    ADecSignal *signal_ = nullptr;
    struct OH_AVCodecAsyncCallback cb_ {};
    bool isFirstFrame_ = true;
    bool isStoped_ = false;
};
} // namespace Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_AUDIO_OPUS_DECODER_PLUGIN_H