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

#ifndef HISTREAMER_PIPELINE_VIDEO_ASYNC_DECODER_FILTER_H
#define HISTREAMER_PIPELINE_VIDEO_ASYNC_DECODER_FILTER_H

#ifdef VIDEO_SUPPORT

#include "filters/codec/async_codec_filter.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
class VideoAsyncDecoderFilter : public AsyncCodecFilter {
public:
    explicit VideoAsyncDecoderFilter(const std::string &name);
    ~VideoAsyncDecoderFilter() override;

    ErrorCode Prepare() override;

    bool Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta) override;

    void HandleOneFrame(const std::shared_ptr<AVBuffer>& data) override;

    ErrorCode ConfigurePluginParams() override;
private:
    struct VideoDecoderFormat {
        std::string mime;
        uint32_t width;
        uint32_t height;
        Plugin::VideoPixelFormat format;
        std::vector<uint8_t> codecConfig;
    };
    ErrorCode SetVideoDecoderFormat(const std::shared_ptr<const Plugin::Meta>& meta);

    ErrorCode AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta) override;

    ErrorCode ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta) override;

    VideoDecoderFormat vdecFormat_ {};
};
}
}
}
#endif
#endif // HISTREAMER_PIPELINE_VIDEO_ASYNC_DECODER_FILTER_H