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

#include "buffer/avbuffer_queue/include/avbuffer_queue_producer_impl.h"
#include "buffer/avbuffer_queue/include/avbuffer_queue_impl.h"

namespace OHOS {
namespace Media {

AVBufferQueueProducerImpl::AVBufferQueueProducerImpl(std::shared_ptr<AVBufferQueueImpl>& bufferQueue)
    : AVBufferQueueProducerStub(), bufferQueue_(bufferQueue) {
}

Status AVBufferQueueProducerImpl::RequestBuffer(std::shared_ptr<AVBuffer>& buffer,
                                                 const AVBufferConfig& config, int32_t timeoutMs)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->RequestBuffer(buffer, config, timeoutMs);
}

Status AVBufferQueueProducerImpl::PushBuffer(uint64_t uniqueId, bool cancel)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->PushBuffer(uniqueId, cancel);
}

Status AVBufferQueueProducerImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->PushBuffer(buffer, cancel);
}

Status AVBufferQueueProducerImpl::ReturnBuffer(uint64_t uniqueId, bool cancel)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->ReturnBuffer(uniqueId, cancel);
}

Status AVBufferQueueProducerImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->ReturnBuffer(buffer, cancel);
}

Status AVBufferQueueProducerImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->AttachBuffer(buffer, isFilled);
}

Status AVBufferQueueProducerImpl::DetachBuffer(uint64_t uniqueId)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->DetachBuffer(uniqueId);
}

Status AVBufferQueueProducerImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->DetachBuffer(buffer);
}

Status AVBufferQueueProducerImpl::SetBufferFilledListener(sptr<IBrokerListener>& listener)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->SetBufferFilledListener(listener);
}

Status AVBufferQueueProducerImpl::SetBufferAvailableListener(sptr<IProducerListener>& listener)
{
    if (bufferQueue_ == nullptr) {
        LOG_E("buffer queue is null")
        return Status::ERROR_NULL_BUFFER_QUEUE;
    }

    return bufferQueue_->SetProducerListener(listener);
}

} // namespace Media
} // namespace OHOS