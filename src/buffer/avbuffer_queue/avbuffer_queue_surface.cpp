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
#include "buffer/avbuffer_queue/include/avbuffer_queue_consumer_impl.h"
#include "common/log.h"

namespace OHOS {
namespace Media {

sptr<AVSurfaceWrapperProducer> AVSurfaceWrapperProducer::CreateSurfaceWrapperProducer(
        sptr<Surface>& surface, const std::string& name)
{
    FALSE_RETURN_V(surface != nullptr, nullptr);

    auto bufferQueue = std::make_shared<AVBufferQueueSurfaceWrapper>(surface, name);
    return bufferQueue->GetSurfaceWrapperProducer();
}

sptr<AVSurfaceWrapperConsumer> AVSurfaceWrapperConsumer::CreateSurfaceWrapperConsumer(
        sptr<Surface>& surface, const std::string& name)
{
    FALSE_RETURN_V(surface != nullptr, nullptr);

    auto bufferQueue = std::make_shared<AVBufferQueueSurfaceWrapper>(surface, name);
    return bufferQueue->GetSurfaceWrapperConsumer();
}

AVBufferQueueSurfaceWrapper::AVBufferQueueSurfaceWrapper(sptr<Surface>& surface, const std::string& name):
        AVBufferQueueImpl(surface->GetQueueSize(), MemoryType::UNKNOWN_MEMORY, name), surface_(surface)
{
    for (uint32_t i = 0; i < surface->GetQueueSize(); i++) {
        auto buffer = AVBuffer::CreateAVBuffer();
        cachedBufferMap_[buffer->GetUniqueId()] = buffer;
        freeBufferList_.emplace_back(buffer->GetUniqueId());
    }
}

sptr<AVSurfaceWrapperProducer> AVBufferQueueSurfaceWrapper::GetSurfaceWrapperProducer()
{
    std::lock_guard<std::mutex> lockGuard(producerCreatorMutex_);
    sptr<AVSurfaceWrapperProducerImpl> producer = nullptr;
    if (producer_ == nullptr || producer_->GetSptrRefCount() <= 0) {
        auto shared_this = std::static_pointer_cast<AVBufferQueueSurfaceWrapper>(shared_from_this());
        if (shared_this == nullptr) {
            MEDIA_LOG_E("dynamic_pointer_cast failed");
            return nullptr;
        }
        producer = new AVSurfaceWrapperProducerImpl(shared_this);
        producer_ = producer;
    }

    return producer_.promote();
}

sptr<AVSurfaceWrapperConsumer> AVBufferQueueSurfaceWrapper::GetSurfaceWrapperConsumer()
{
    std::lock_guard<std::mutex> lockGuard(consumerCreatorMutex_);
    sptr<AVSurfaceWrapperConsumerImpl> consumer = nullptr;
    if (consumer_ == nullptr || consumer_->GetSptrRefCount() <= 0) {
        auto shared_this = std::static_pointer_cast<AVBufferQueueSurfaceWrapper>(shared_from_this());
        if (shared_this == nullptr) {
            MEDIA_LOG_E("dynamic_pointer_cast failed");
            return nullptr;
        }
        consumer = new AVSurfaceWrapperConsumerImpl(shared_this);
        consumer_ = consumer;
    }

    return consumer_.promote();
}

uint32_t AVBufferQueueSurfaceWrapper::GetQueueSize() const
{
    return surface_->GetQueueSize();
}

Status AVBufferQueueSurfaceWrapper::SetQueueSize(uint32_t size)
{
    auto ret = surface_->SetQueueSize(size);
    if (ret != 0) {
        MEDIA_LOG_E("set queue size failed, ret = %d", ret);
        return Status::ERROR_SURFACE_INNER;
    }

    std::lock_guard<std::mutex> lockGuard(queueMutex_);

    auto curSize = cachedBufferMap_.size();
    if (size > curSize) {
        for (uint32_t i = 0; i < size - curSize; ++i) {
            auto buffer = AVBuffer::CreateAVBuffer();
            cachedBufferMap_[buffer->GetUniqueId()] = buffer;
            freeBufferList_.emplace_back(buffer->GetUniqueId());
        }
    }

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::BindSurface(
        std::shared_ptr<AVBuffer>& buffer, sptr<SurfaceBuffer>& surfaceBuffer, int32_t fence)
{
    std::lock_guard<std::mutex> lockGuard(queueMutex_);
    if (freeBufferList_.empty()) {
        MEDIA_LOG_W("cannot find free buffer, alloc new one");
        buffer = AVBuffer::CreateAVBuffer();
        cachedBufferMap_[buffer->GetUniqueId()] = buffer;
    } else {
        buffer = cachedBufferMap_[freeBufferList_.front()];
        freeBufferList_.pop_front();

    }

    // todo:需要AVBuffer实现对SurfaceBuffer的封装
//    buffer->surfaceBuffer_ = surfaceBuffer;
//    buffer->fence_ = fence;

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::UnbindSurface(uint64_t uniqueId, sptr<SurfaceBuffer>& surfaceBuffer, int32_t& fence,
                                                  BufferFlushConfig& config)
{
    std::lock_guard<std::mutex> lockGuard(queueMutex_);

    auto it = cachedBufferMap_.find(uniqueId);
    if (it == cachedBufferMap_.end()) {
        MEDIA_LOG_E("cannot find buffer id = %llu", uniqueId);
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    // todo:需要AVBuffer实现对SurfaceBuffer的封装
//    surfaceBuffer = cachedBufferMap_[uniqueId]->surfaceBuffer_;
//    cachedBufferMap_[uniqueId]->surfaceBuffer_ = nullptr;
    freeBufferList_.emplace_back(uniqueId);

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::RequestBuffer(
        std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config, int32_t timeoutMs)
{
    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    int32_t fence;
    BufferRequestConfig surfaceBufferConfig = config.surfaceBufferConfig;
    NZERO_RETURN_V(surface_->RequestBuffer(surfaceBuffer, fence, surfaceBufferConfig),
                   Status::ERROR_SURFACE_INNER);

    return BindSurface(buffer, surfaceBuffer, fence);
}

Status AVBufferQueueSurfaceWrapper::CancelBuffer(uint64_t uniqueId)
{
    // todo:需要AVBuffer实现对SurfaceBuffer的封装
//    NZERO_RETURN_V(surface_->CancelBuffer(cachedBufferMap_[uniqueId]->surfaceBuffer_),
//                   Status::ERROR_SURFACE_INNER);

    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    int32_t fence;
    BufferFlushConfig config;
    return UnbindSurface(uniqueId, surfaceBuffer, fence, config);
}

Status AVBufferQueueSurfaceWrapper::PushBuffer(uint64_t uniqueId, bool available)
{
    if (brokerListener_ != nullptr) {
        std::lock_guard<std::mutex> lockGuard(brokerListenerMutex_);
        if (brokerListener_ != nullptr) {
            brokerListener_->OnBufferFilled(cachedBufferMap_[uniqueId]);
            return Status::OK;
        }
    }

    return ReturnBuffer(uniqueId, available);
}

Status AVBufferQueueSurfaceWrapper::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    FALSE_RETURN_V(buffer != nullptr, Status::ERROR_NULL_POINT_BUFFER);

    return PushBuffer(buffer->GetUniqueId(), available);
}

Status AVBufferQueueSurfaceWrapper::ReturnBuffer(uint64_t uniqueId, bool available)
{
    if (!available) {
        return CancelBuffer(uniqueId);
    }

    int32_t fence;
    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    BufferFlushConfig config;
    NOK_RETURN(UnbindSurface(uniqueId, surfaceBuffer, fence, config));

    auto res = surface_->FlushBuffer(surfaceBuffer, fence, config);
    if (res != 0) {
        MEDIA_LOG_E("surface buffer flush failed %d", res);
        return Status::ERROR_SURFACE_INNER;
    }

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    FALSE_RETURN_V(buffer != nullptr, Status::ERROR_NULL_POINT_BUFFER);

    return ReturnBuffer(buffer->GetUniqueId(), available);
}

Status AVBufferQueueSurfaceWrapper::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled)
{
    FALSE_RETURN_V(buffer != nullptr, Status::ERROR_NULL_POINT_BUFFER);

    FALSE_RETURN_V(!isFilled, Status::ERROR_INVALID_PARAMETER);

    // todo:需要AVBuffer实现对SurfaceBuffer的封装
//    FALSE_RETURN_V(buffer->surfaceBuffer_ != nullptr, Status::ERROR_NULL_SURFACE_BUFFER);

//    NZERO_RETURN_V(surface_->AttachBuffer(buffer->surfaceBuffer_), Status::ERROR_SURFACE_INNER);

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::DetachBuffer(uint64_t uniqueId)
{
    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    int32_t fence;
    BufferFlushConfig config;
    NOK_RETURN(UnbindSurface(uniqueId, surfaceBuffer, fence, config));

    NZERO_RETURN_V(surface_->DetachBuffer(surfaceBuffer), Status::ERROR_SURFACE_INNER);

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    FALSE_RETURN_V(buffer != nullptr, Status::ERROR_NULL_POINT_BUFFER);

    NOK_RETURN(DetachBuffer(buffer->GetUniqueId()));

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::AcquireBuffer(std::shared_ptr<AVBuffer>& buffer)
{
    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    int32_t fence;
    int64_t timestamp; // todo:怎么赋值
    Rect range;
    NZERO_RETURN_V(surface_->AcquireBuffer(surfaceBuffer, fence, timestamp, range),
                   Status::ERROR_SURFACE_INNER);

    NOK_RETURN(BindSurface(buffer, surfaceBuffer, fence));

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::ReleaseBuffer(uint64_t uniqueId)
{
    sptr<SurfaceBuffer> surfaceBuffer = nullptr;
    int32_t fence;
    BufferFlushConfig config;
    NOK_RETURN(UnbindSurface(uniqueId, surfaceBuffer, fence, config));

    NZERO_RETURN_V(surface_->ReleaseBuffer(surfaceBuffer, fence), Status::ERROR_SURFACE_INNER);

    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    FALSE_RETURN_V(buffer != nullptr, Status::ERROR_NULL_POINT_BUFFER);

    return ReleaseBuffer(buffer->GetUniqueId());
}

Status AVBufferQueueSurfaceWrapper::SetBrokerListener(sptr<IBrokerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
    brokerListener_ = listener;
    return Status::OK;
}

Status AVBufferQueueSurfaceWrapper::SetProducerListener(sptr<IProducerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
    producerListener_ = listener;

    return Status::OK;
}

class SurfaceConsumerListener: public IBufferConsumerListener
{
public:
    explicit SurfaceConsumerListener(std::function<void()> releaseBufferFunc):
            onReleaseBufferFunc_(std::move(releaseBufferFunc)) { }

    void OnBufferAvailable() override {
        onReleaseBufferFunc_();
    }

private:
    std::function<void(void)> onReleaseBufferFunc_;
};

Status AVBufferQueueSurfaceWrapper::SetConsumerListener(sptr<IConsumerListener>& listener)
{
    auto releaseBufferFunc = [this]()->void {
        std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
        if (consumerListener_ != nullptr) {
            consumerListener_->OnBufferAvailable();
        }
    };

    std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
    if (listener == nullptr) {
        surfaceConsumerListener_ = nullptr;
        surface_->RegisterConsumerListener(nullptr);
    } else {
        surfaceConsumerListener_ = new SurfaceConsumerListener(releaseBufferFunc);
        surface_->RegisterConsumerListener(surfaceConsumerListener_);
    }

    consumerListener_ = listener;

    return Status::OK;
}

sptr<Surface> AVSurfaceWrapperProducerImpl::GetConsumerSurface()
{
    return bufferQueue_->GetSurface();
}

Status AVSurfaceWrapperProducerImpl::RequestBuffer(
        std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config, int32_t timeoutMs)
{
    return bufferQueue_->RequestBuffer(buffer, config, timeoutMs);
}

Status AVSurfaceWrapperProducerImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    return bufferQueue_->PushBuffer(buffer, available);
}

Status AVSurfaceWrapperProducerImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    return bufferQueue_->ReturnBuffer(buffer, available);
}

Status AVSurfaceWrapperProducerImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled)
{
    return bufferQueue_->AttachBuffer(buffer, isFilled);
}

Status AVSurfaceWrapperProducerImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    return bufferQueue_->DetachBuffer(buffer);
}

Status AVSurfaceWrapperProducerImpl::SetBufferFilledListener(sptr<IBrokerListener>& listener)
{
    return bufferQueue_->SetBrokerListener(listener);
}

Status AVSurfaceWrapperProducerImpl::SetBufferAvailableListener(sptr<IProducerListener>& listener)
{
    return bufferQueue_->SetProducerListener(listener);
}

Status AVSurfaceWrapperProducerImpl::PushBuffer(uint64_t uniqueId, bool available)
{
    return bufferQueue_->PushBuffer(uniqueId, available);
}

Status AVSurfaceWrapperProducerImpl::ReturnBuffer(uint64_t uniqueId, bool available)
{
    return bufferQueue_->ReturnBuffer(uniqueId, available);
}

Status AVSurfaceWrapperProducerImpl::DetachBuffer(uint64_t uniqueId)
{
    return bufferQueue_->DetachBuffer(uniqueId);
}

sptr<Surface> AVSurfaceWrapperConsumerImpl::GetProducerSurface() {
    FALSE_RETURN_V(bufferQueue_ != nullptr, nullptr);

    return bufferQueue_->GetSurface();
}

Status AVSurfaceWrapperConsumerImpl::AcquireBuffer(std::shared_ptr<AVBuffer>& buffer)
{
    return bufferQueue_->AcquireBuffer(buffer);
}

Status AVSurfaceWrapperConsumerImpl::ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    return bufferQueue_->ReleaseBuffer(buffer);
}

Status AVSurfaceWrapperConsumerImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled)
{
    return bufferQueue_->AttachBuffer(buffer, isFilled);
}

Status AVSurfaceWrapperConsumerImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    return bufferQueue_->DetachBuffer(buffer);
}

Status AVSurfaceWrapperConsumerImpl::SetBufferAvailableListener(sptr<IConsumerListener>& listener)
{
    return bufferQueue_->SetConsumerListener(listener);
}

}
}