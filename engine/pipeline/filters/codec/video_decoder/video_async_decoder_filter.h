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

private:
    uint32_t GetInBufferPoolSize() override;

    uint32_t GetOutBufferPoolSize() override;

    std::shared_ptr<Allocator> GetAllocator() override;

    Plugin::TagMap GetNegotiateParams(const Plugin::TagMap& upstreamParams) override;

    uint32_t CalculateBufferSize(const std::shared_ptr<const OHOS::Media::Plugin::Meta> &meta) override;

    void SetMaxSamplesPerFrame(std::shared_ptr<Plugin::Meta>& meta) override;
};
}
}
}
#endif // VIDEO_SUPPORT
#endif // HISTREAMER_PIPELINE_VIDEO_ASYNC_DECODER_FILTER_H