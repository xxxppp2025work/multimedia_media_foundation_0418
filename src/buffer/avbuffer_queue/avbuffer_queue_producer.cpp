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

#include "avbuffer_queue_producer_impl.h"
#include "avbuffer_queue_impl.h"

namespace OHOS::Media {
    AVBufferQueueProducerImpl::AVBufferQueueProducerImpl(std::shared_ptr<AVBufferQueueImpl>& bufferQueue)
        : AVBufferQueueProducer(), bufferQueue_(bufferQueue) {
    }

    int32_t AVBufferQueueProducerImpl::RequestBuffer(std::shared_ptr<AVBuffer>& buffer,
                                                     const AVBufferConfig& config, int32_t timeoutMs)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->RequestBuffer(buffer, config, timeoutMs);
    }

    int32_t AVBufferQueueProducerImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->PushBuffer(buffer, cancel);
    }

    int32_t AVBufferQueueProducerImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->ReturnBuffer(buffer, cancel);
    }

    int32_t AVBufferQueueProducerImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->AttachBuffer(buffer);
    }

    int32_t AVBufferQueueProducerImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->DetachBuffer(buffer);
    }

    int32_t AVBufferQueueProducerImpl::SetBufferFilledListener(std::shared_ptr<IAVBufferFilledListener>& listener)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->SetBufferFilledListener(listener);
    }

    int32_t AVBufferQueueProducerImpl::SetBufferAvailableListener(std::shared_ptr<IAVBufferAvailableListener>& listener)
    {
        if (bufferQueue_ == nullptr) {
            LOG_E("buffer queue is null")
            return -1;
        }

        return bufferQueue_->SetProducerListener(listener);
    }
}