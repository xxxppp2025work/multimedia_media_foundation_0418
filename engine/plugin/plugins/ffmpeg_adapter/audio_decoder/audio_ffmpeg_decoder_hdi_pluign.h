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

#ifndef HISTREAMER_AUDIO_FFMPEG_DECODER_HDI_PLUIGN_H
#define HISTREAMER_AUDIO_FFMPEG_DECODER_HDI_PLUIGN_H

#ifdef __cplusplus
extern "C" {
#endif
#include "libavcodec/avcodec.h"
#ifdef __cplusplus
};
#endif

#include <memory>
#include <vector>
#include "codec_component_if.h"
#include "foundation/osal/thread/mutex.h"
#include "plugin/interface/hcodec_plugin.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
class AudioFfmpegDecoderHdiPlugin {
public:
    explicit AudioFfmpegDecoderHdiPlugin(std::shared_ptr<const AVCodec> codec);
    ~AudioFfmpegDecoderHdiPlugin();
    int32_t Init();
    int32_t SetParameter(const Param* params, int paramCnt);
    int32_t GetParameter(Param* params, int paramCnt);
    int32_t Start();
    int32_t Stop();
    int32_t Flush(DirectionType directType);
    int32_t QueueInput(const CodecInputInfo* inputData, uint32_t timeoutMs);
    int32_t DequeueInput(uint32_t timeoutMs, CodecInputInfo* inputData);
    int32_t QueueOutput(CodecOutputInfo* outInfo, uint32_t timeoutMs, int releaseFenceFd);
    int32_t DequeueOutput(uint32_t timeoutMs, int* acquireFd, CodecOutputInfo* outInfo);

private:
    template<typename T>
    static bool FindInParameterThenAssign(T& target, ParamKey key, const Param* param, int paramCnt);

    int32_t SendBufferLocked(const CodecInputInfo* inputData);

    int32_t WriteToBuffer(CodecOutputInfo* inputData);

    int32_t ReceiveBufferLocked();

    int32_t ReceiveBuffer();

private:
    mutable OSAL::Mutex avMutex_ {};
    const std::shared_ptr<const AVCodec> avCodec_ {};
    std::shared_ptr<AVCodecContext> avCodecContext_ {};
    std::shared_ptr<AVFrame> cachedFrame_ {};

    std::vector<uint8_t> paddedBuffer_ {};
    size_t paddedBufferSize_ {0};

    CodecOutputInfo* outBuffer_ {nullptr};
};
} // namespace Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_AUDIO_FFMPEG_DECODER_HDI_PLUIGN_H
