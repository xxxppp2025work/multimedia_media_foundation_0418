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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_IMPL_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_IMPL_H

#include "avbuffer_queue_impl.h"
#include "avbuffer_queue_producer.h"

namespace OHOS::Media {
    class AVBufferQueueProducerImpl: public AVBufferQueueProducer {
    public:
        explicit AVBufferQueueProducerImpl(std::shared_ptr<AVBufferQueueImpl>& bufferQueue);
        ~AVBufferQueueProducerImpl() override = default;
        AVBufferQueueProducerImpl(const AVBufferQueueProducerImpl&) = delete;
        AVBufferQueueProducerImpl operator= (const AVBufferQueueProducerImpl&) = delete;

        int32_t RequestBuffer(std::shared_ptr<AVBuffer>& buffer,
                              const AVBufferConfig& config, int32_t timeoutMs) override;
        int32_t PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel) override;
        int32_t ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel) override;

        int32_t AttachBuffer(std::shared_ptr<AVBuffer>& buffer) override;
        int32_t DetachBuffer(const std::shared_ptr<AVBuffer>& buffer) override;

        int32_t SetBufferFilledListener(std::shared_ptr<IAVBufferFilledListener>& listener) override;
        int32_t SetBufferAvailableListener(std::shared_ptr<IAVBufferAvailableListener>& listener) override;

    private:
        std::shared_ptr<AVBufferQueueImpl> bufferQueue_;
    };
}

#endif //HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_IMPL_H
