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

#ifndef HISTREAMER_PIPELINE_FILTER_AUDIO_ASYNC_DECODER_H
#define HISTREAMER_PIPELINE_FILTER_AUDIO_ASYNC_DECODER_H

#include "pipeline/filters/codec/async_codec_filter.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
class AudioAsyncDecoderFilter : public AsyncCodecFilter {
public:
    explicit AudioAsyncDecoderFilter(const std::string &name);
    ~AudioAsyncDecoderFilter() override;

    ErrorCode Prepare() override;

    bool Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta) override;

    void HandleOneFrame(const std::shared_ptr<AVBuffer>& data) override;
private:
    ErrorCode ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta> &meta) override;

    ErrorCode AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta) override;
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PIPELINE_FILTER_AUDIO_ASYNC_DECODER_H
