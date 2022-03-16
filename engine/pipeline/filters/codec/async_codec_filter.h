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

#ifndef HISTREAMER_PIPELINE_FILTER_ASYNC_CODEC_H
#define HISTREAMER_PIPELINE_FILTER_ASYNC_CODEC_H

#include "pipeline/filters/codec/codec_filter_base.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
class AsyncCodecFilter : public CodecFilterBase {
public:
    explicit AsyncCodecFilter(const std::string &name);
    ~AsyncCodecFilter() override;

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
    virtual uint32_t GetInBufferPoolSize() = 0;

    virtual uint32_t GetOutBufferPoolSize() = 0;

    virtual uint32_t CalculateBufferSize(const std::shared_ptr<const OHOS::Media::Plugin::Meta> &meta) = 0;

    virtual Plugin::TagMap GetNegotiateParams(const Plugin::TagMap& upstreamParams);

    virtual std::shared_ptr<Allocator> GetAllocator();

    virtual void SetMaxSamplesPerFrame(std::shared_ptr<Plugin::Meta>& meta) = 0;

    Plugin::BufferMetaType bufferMetaType_ = {};

    Plugin::TagMap sinkParams_ {};

private:
    void HandleFrame();

    void FinishFrame();

    ErrorCode ConfigurePlugin();

    ErrorCode QueueAllBufferInPoolToPluginLocked();

    void HandleOneFrame(const std::shared_ptr<AVBuffer>& data);

    ErrorCode AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta);

    ErrorCode ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta> &meta);

    void OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input) override;

    void OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output) override;

    std::shared_ptr<BufferPool<AVBuffer>> outBufPool_ {nullptr};

    Capability capNegWithDownstream_ {};
    Capability capNegWithUpstream_ {};

    // dequeue from es bufferQ then enqueue to plugin
    std::shared_ptr<OHOS::Media::OSAL::Task> handleFrameTask_ {};

    // this task will dequeue from the plugin and then push to downstream
    std::shared_ptr<OHOS::Media::OSAL::Task> pushTask_ {nullptr};

    std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> inBufQue_ {nullptr};
    std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> outBufQue_ {nullptr}; // PCM data

    bool isFlushing_ {false};
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PIPELINE_FILTER_ASYNC_CODEC_H
