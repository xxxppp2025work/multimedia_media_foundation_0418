/*
 * Copyright (c) 2021-2021 Huawei Device Co., Ltd.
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

    /**
     *
     * @param inPort
     * @param buffer
     * @param offset always ignore this parameter
     * @return
     */
    ErrorCode PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset) override;

    void FlushStart() override;

    void FlushEnd() override;

    ErrorCode QueueAllBufferInPoolToPluginLocked();

    void HandleFrame();

    void HandleOneFrame(const std::shared_ptr<AVBuffer> &data);

    void FinishFrame();

protected:
    struct VideoDecoderFormat {
        std::string mime;
        uint32_t width;
        uint32_t height;
        Plugin::VideoPixelFormat format;
        std::vector<uint8_t> codecConfig;
    };

    ErrorCode ConfigurePlugin();

    std::shared_ptr<Allocator> DecideOutPutAllocator();

    void OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input) override;

    void OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output) override;

    std::shared_ptr<BufferPool<AVBuffer>> outBufPool_ {nullptr};

    Capability capNegWithDownstream_;
    Capability capNegWithUpstream_;

    // dequeue from es bufferQ then enqueue to plugin
    std::shared_ptr<OHOS::Media::OSAL::Task> handleFrameTask_ {};

    // this task will dequeue from the plugin and then push to downstream
    std::shared_ptr<OHOS::Media::OSAL::Task> pushTask_ {nullptr};

    std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> inBufQue_ {nullptr};
    std::shared_ptr<OHOS::Media::BlockingQueue<OHOS::Media::AVBufferPtr>> outBufQue_ {nullptr}; // PCM data

    Plugin::TagMap sinkParams_;
    VideoDecoderFormat vdecFormat_;

private:
    virtual ErrorCode ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta> &meta) = 0;

    virtual ErrorCode AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta) = 0;

    ErrorCode ConfigureVideoPluginParams();

    bool isFlushing_ {false};
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PIPELINE_FILTER_ASYNC_CODEC_H
