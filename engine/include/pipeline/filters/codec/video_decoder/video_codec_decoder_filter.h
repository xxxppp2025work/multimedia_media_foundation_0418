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

#ifndef HISTREAMER_VIDEO_CODEC_DECODER_FILTER_H
#define HISTREAMER_VIDEO_CODEC_DECODER_FILTER_H

#ifdef VIDEO_SUPPORT

#include "pipeline/filters/codec/async_mode.h"
#include "pipeline/filters/codec/codec_filter_base.h"

namespace OHOS::MediaAVCodec{
    class AVCodecVideoDecoder;
}

namespace OHOS {
    namespace Media {
        namespace Pipeline {
            class VDecSignal;
            class VDecCallback;
            class VideoCodecDecoderFilter : public CodecFilterBase{
            public:
                explicit VideoCodecDecoderFilter(const std::string& name, std::shared_ptr<AsyncMode> codecMode);
                ~VideoCodecDecoderFilter();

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

                ErrorCode SetVideoSurface(sptr<Surface> surface);

                void InputFunc();
                void OutputFunc();
                void HandleInputEOS(const uint32_t &index);
                int32_t HandleNormalInput(const uint32_t &index, const int64_t &pts, const size_t &size);


            private:
                std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> filterInBufQue_ {nullptr};
                std::unique_ptr<std::thread> inputLoop_ = nullptr;
                std::unique_ptr<std::thread> outputLoop_ = nullptr;
                std::atomic<bool> isRunning_ = false;
                std::shared_ptr<MediaAVCodec::AVCodecVideoDecoder> videoDec_ = nullptr;
                std::shared_ptr<VDecCallback> cb_ = nullptr;
                std::shared_ptr<VDecSignal> signal_ = nullptr;
                sptr<Surface> surface_;
            };
        }
    }
}
#endif // VIDEO_SUPPORT

#endif //HISTREAMER_VIDEO_CODEC_DECODER_FILTER_H
