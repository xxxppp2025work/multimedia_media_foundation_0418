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

#ifndef HISTREAMER_PIPELINE_FILTER_SYNC_CODEC_H
#define HISTREAMER_PIPELINE_FILTER_SYNC_CODEC_H

#include "pipeline/filters/codec/codec_filter_base.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
class SyncCodecFilter : public CodecFilterBase {
public:
    explicit SyncCodecFilter(const std::string &name);
    ~SyncCodecFilter() override;

    ErrorCode Start() override;

    ErrorCode Stop() override;

    ErrorCode Prepare() override;

    bool Negotiate(const std::string& inPort,
                   const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                   Plugin::Capability& negotiatedCap,
                   const Plugin::TagMap& upstreamParams,
                   Plugin::TagMap& downstreamParams) override;

    bool Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta) override;

    ErrorCode PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset) override;

    void FlushStart() override;

    void FlushEnd() override;

protected:
    virtual Plugin::TagMap GetNegotiateParams(const Plugin::TagMap& upstreamParams);

    virtual uint32_t GetOutBufferPoolSize() = 0;

    virtual uint32_t CalculateBufferSize(const std::shared_ptr<const OHOS::Media::Plugin::Meta> &meta) = 0;

    virtual void SetMaxSamplesPerFrame(std::shared_ptr<Plugin::Meta>& meta) = 0;

    Plugin::BufferMetaType bufferMetaType_ = {};

private:
    ErrorCode FinishFrame();

    ErrorCode ConfigurePlugin();

    std::shared_ptr<Allocator> GetAllocator();

    ErrorCode HandleFrame(const std::shared_ptr<AVBuffer>& buffer);

    ErrorCode AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta);

    ErrorCode ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta> &meta);

    void OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input) override;

    void OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output) override;

    bool isFlushing_ {false};
    std::shared_ptr<BufferPool<AVBuffer>> outBufPool_ {};

    Capability capNegWithUpstream_ {};
    Capability capNegWithDownstream_ {};
};
} // Pipeline
} // Media
} // OHOS
#endif // HISTREAMER_PIPELINE_FILTER_SYNC_CODEC_H
