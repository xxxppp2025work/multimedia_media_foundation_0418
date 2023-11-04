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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H

#include "buffer/avbuffer_queue_producer_interface.h"
#include "iremote_stub.h"
#include "surface.h"

namespace OHOS {
namespace Media {

class AVBufferQueueProducer: public IRemoteStub<AVBufferQueueProducerInterface> {
public:
    ~AVBufferQueueProducer() override = default;
    AVBufferQueueProducer(const AVBufferQueueProducer&) = delete;

    Status RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                                  const AVBufferConfig& config, int32_t timeoutMs) override = 0;
    Status PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override = 0;
    Status ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override = 0;

    Status AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled) override = 0;
    Status DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) override = 0;

    Status SetBufferFilledListener(sptr<IBrokerListener>& listener) override = 0;
    Status SetBufferAvailableListener(sptr<IProducerListener>& listener) override = 0;

protected:
    AVBufferQueueProducer() = default;
};

class AVSurfaceWrapperProducer: public virtual AVBufferQueueProducer {
public:
    static sptr<AVSurfaceWrapperProducer> CreateSurfaceWrapperProducer(
            sptr<Surface>& surface, const std::string& name="");

    virtual sptr<Surface> GetConsumerSurface() = 0;

    Status RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                         const AVBufferConfig& config, int32_t timeoutMs) override = 0;
    Status PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override = 0;
    Status ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override = 0;

    Status AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled) override = 0;
    Status DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) override = 0;

    Status SetBufferFilledListener(sptr<IBrokerListener>& listener) override = 0;
    Status SetBufferAvailableListener(sptr<IProducerListener>& listener) override = 0;
};

} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H
