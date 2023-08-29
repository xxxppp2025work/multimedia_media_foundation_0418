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

#ifndef HISTREAMER_AUDIO_CODEC_DECODER_H
#define HISTREAMER_AUDIO_CODEC_DECODER_H

#include "pipeline/filters/codec/async_mode.h"
#include "pipeline/filters/codec/codec_filter_base.h"

namespace OHOS::MediaAVCodec{
class AVCodecAudioDecoder;
}

namespace OHOS {
namespace Media {
namespace Pipeline {
class ADecSignal;
class ADecCallback;
class AudioCodecDecoderFilter : public CodecFilterBase{
public:
    explicit AudioCodecDecoderFilter(const std::string& name, std::shared_ptr<AsyncMode> codecMode);
    ~AudioCodecDecoderFilter();

    ErrorCode Prepare() override;

    ErrorCode Start() override;

    ErrorCode Stop() override;

    ErrorCode Release();

    void FlushStart() override;

    void FlushEnd() override;

    bool Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta,
                   Plugin::Meta& upstreamParams, Plugin::Meta& downstreamParams) override;

    bool Negotiate(const std::string& inPort,
                   const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                   Plugin::Capability& negotiatedCap,
                   const Plugin::Meta& upstreamParams,
                   Plugin::Meta& downstreamParams) override;

    ErrorCode PushData(const std::string& inPort, const AVBufferPtr& buffer, int64_t offset) override;

    void OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input) override;

    void OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output) override;

    void InputFunc();
    void OutputFunc();
    void HandleInputEOS(const uint32_t &index);
    int32_t HandleNormalInput(const uint32_t &index, const int64_t &pts, const size_t &size);

private:
    std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> filterInBufQue_ {nullptr};
    std::unique_ptr<std::thread> inputLoop_ = nullptr;
    std::unique_ptr<std::thread> outputLoop_ = nullptr;
    std::atomic<bool> isRunning_ = false;
    std::shared_ptr<MediaAVCodec::AVCodecAudioDecoder> audioDec_ = nullptr;
    std::shared_ptr<ADecCallback> cb_ = nullptr;
    std::shared_ptr<ADecSignal> signal_ = nullptr;
    sptr<Surface> surface_;
};
}
}
}

#endif //HISTREAMER_AUDIO_CODEC_DECODER_H
