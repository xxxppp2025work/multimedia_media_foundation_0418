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

#include "buffer/avbuffer_queue/include/avbuffer_queue_impl.h"
#include "buffer/avbuffer_queue/include/avbuffer_queue_producer_impl.h"
#include "buffer/avbuffer_queue/include/avbuffer_queue_consumer_impl.h"
#include "common/log.h"
#include "meta/media_types.h"

namespace OHOS {
namespace Media {

std::shared_ptr<AVBufferQueue> AVBufferQueue::Create(
        uint32_t size, MemoryType type, const std::string& name)
{
    return std::make_shared<AVBufferQueueImpl>(size, type, name);
}

std::shared_ptr<AVBufferQueue> AVBufferQueue::CreateAsSurfaceProducer(
        sptr<Surface>& surface, const std::string& name)
{
    FALSE_RETURN_V(surface != nullptr, nullptr);

    return std::make_shared<AVBufferQueueSurfaceWrapper>(
            surface, name, AVBufferQueueSurfaceWrapper::PRODUCER_WRAPPER);
}

std::shared_ptr<AVBufferQueue> AVBufferQueue::CreateAsSurfaceConsumer(
        sptr<Surface>& surface, const std::string& name)
{
    FALSE_RETURN_V(surface != nullptr, nullptr);

    return std::make_shared<AVBufferQueueSurfaceWrapper>(
            surface, name, AVBufferQueueSurfaceWrapper::CONSUMER_WRAPPER);
}

std::shared_ptr<AVBufferQueueProducer> AVBufferQueueImpl::GetLocalProducer()
{
    std::lock_guard<std::mutex> lockGuard(producerCreatorMutex_);
    std::shared_ptr<AVBufferQueueProducerImpl> producer = nullptr;
    if (localProducer_.expired()) {
        auto shared_this = shared_from_this();
        FALSE_RETURN_V(shared_this != nullptr, nullptr);
        producer = std::make_shared<AVBufferQueueProducerImpl>(shared_this);
        localProducer_ = producer;
    }

    return localProducer_.lock();
}

std::shared_ptr<AVBufferQueueConsumer> AVBufferQueueImpl::GetLocalConsumer()
{
    std::lock_guard<std::mutex> lockGuard(consumerCreatorMutex_);
    std::shared_ptr<AVBufferQueueConsumerImpl> consumer = nullptr;
    if (localConsumer_.expired()) {
        auto shared_this = shared_from_this();
        FALSE_RETURN_V(shared_this != nullptr, nullptr);
        consumer = std::make_shared<AVBufferQueueConsumerImpl>(shared_this);
        localConsumer_ = consumer;
    }
    return localConsumer_.lock();
}

sptr<AVBufferQueueProducer> AVBufferQueueImpl::GetProducer()
{
    std::lock_guard<std::mutex> lockGuard(producerCreatorMutex_);
    sptr<AVBufferQueueProducerImpl> producer = nullptr;
    if (producer_ == nullptr || producer_->GetSptrRefCount() <= 0) {
        auto shared_this = shared_from_this();
        FALSE_RETURN_V(shared_this != nullptr, nullptr);
        producer = new AVBufferQueueProducerImpl(shared_this);
        producer_ = producer;
    }

    return producer_.promote();
}

sptr<AVBufferQueueConsumer> AVBufferQueueImpl::GetConsumer()
{
    std::lock_guard<std::mutex> lockGuard(consumerCreatorMutex_);
    sptr<AVBufferQueueConsumerImpl> consumer = nullptr;
    if (consumer_ == nullptr || consumer_->GetSptrRefCount() <= 0) {
        auto shared_this = shared_from_this();
        FALSE_RETURN_V(shared_this != nullptr, nullptr);
        consumer = new AVBufferQueueConsumerImpl(shared_this);
        consumer_ = consumer;
    }

    return consumer_.promote();
}

AVBufferQueueImpl::AVBufferQueueImpl(const std::string& name):
        AVBufferQueue(), name_(name), size_(0), memoryType_(MemoryType::UNKNOWN_MEMORY)
{
}

AVBufferQueueImpl::AVBufferQueueImpl(uint32_t size, MemoryType type, const std::string& name):
        AVBufferQueue(), name_(name), size_(size), memoryType_(type) {
    if (size_ > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
        size_ = AVBUFFER_QUEUE_MAX_QUEUE_SIZE;
    }
}

uint32_t AVBufferQueueImpl::GetQueueSize()
{
    return size_;
}

Status AVBufferQueueImpl::SetQueueSize(uint32_t size)
{
    if (size <= 0) {
        MEDIA_LOG_E("size <= 0");
        return Status::ERROR_INVALID_BUFFER_SIZE;
    }

    if (size > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
        MEDIA_LOG_E("invalid queueSize[%u] > AVBUFFER_QUEUE_MAX_QUEUE_SIZE[%u]",
                      size, AVBUFFER_QUEUE_MAX_QUEUE_SIZE);
        return Status::ERROR_INVALID_BUFFER_SIZE;
    }

    if (size > size_) {
        size_ = size;
        requestCondition.notify_all();
    } else {
        DeleteBuffers(size_ - size);
        size_ = size;
    }

    return Status::OK;
}

uint32_t AVBufferQueueImpl::GetCachedBufferCount() const
{
    // 确保cachedBufferMap_.size()不会超过MAX_INT32
    return static_cast<uint32_t>(cachedBufferMap_.size());
}

Status AVBufferQueueImpl::PopFromFreeBufferList(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
{
    for (auto it = freeBufferList_.begin(); it != freeBufferList_.end(); it++) {
        if (config <= cachedBufferMap_[*it].config) {
            buffer = cachedBufferMap_[*it].buffer;
            freeBufferList_.erase(it);
            return Status::OK;
        }
    }

    if (freeBufferList_.empty()) {
        buffer = nullptr;
        // 没有可以重用的freeBuffer
        return Status::ERROR_NO_FREE_BUFFER;
    }

    buffer = cachedBufferMap_[freeBufferList_.front()].buffer;
    freeBufferList_.pop_front();

    return Status::OK;
}

Status AVBufferQueueImpl::PopFromDirtyBufferList(std::shared_ptr<AVBuffer>& buffer)
{
    if (dirtyBufferList_.empty()) {
        MEDIA_LOG_W("dirty bufferList is empty");
        return Status::ERROR_NO_DIRTY_BUFFER;
    }

    buffer = cachedBufferMap_[dirtyBufferList_.front()].buffer;
    dirtyBufferList_.pop_front();
    return Status::OK;
}

Status AVBufferQueueImpl::AllocBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
{
    auto bufferImpl = AVBuffer::CreateAVBuffer(config);
    if (bufferImpl == nullptr) {
        MEDIA_LOG_E("CreateAVBuffer failed");
        return Status::ERROR_CREATE_BUFFER;
    }

    // todo:在AllocBuffer函数中将新申请的buffer插入map，合理吗？
    auto uniqueId = bufferImpl->GetUniqueId();
    AVBufferElement ele = {
        .config = bufferImpl->GetConfig(),
        .state = AVBUFFER_STATE_RELEASED,
        .isDeleting = false,
        .buffer = bufferImpl,
    };
    cachedBufferMap_[uniqueId] = ele;
    buffer = bufferImpl;

    return Status::OK;
}

Status AVBufferQueueImpl::RequestReuseBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
{
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    auto uniqueId = buffer->GetUniqueId();
    if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
        MEDIA_LOG_E("can not find uniqueId in cachedBufferMap_");
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    if (config <= cachedBufferMap_[uniqueId].config) {
        // 不需要重新分配，直接更新buffer大小
        cachedBufferMap_[uniqueId].config.size = config.size;
    } else {
        // 重新分配
        DeleteCachedBufferById(uniqueId);
        auto ret = AllocBuffer(buffer, config);
        if (ret != Status::OK) {
            MEDIA_LOG_E("re alloc buffer failed");
            return ret;
        }
    }

    // 注意这里的uniqueId可能因为重新分配buffer而更新，所以需要再次获取
    cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_REQUESTED;

    return Status::OK;
}

void AVBufferQueueImpl::DeleteBuffers(uint32_t count)
{
    if (count <= 0) {
        return;
    }

    std::lock_guard<std::mutex> lockGuard(queueMutex_);
    while (!freeBufferList_.empty()) {
        DeleteCachedBufferById(freeBufferList_.front());
        freeBufferList_.pop_front();
        count--;
        if (count <= 0) {
            return;
        }
    }

    while (!dirtyBufferList_.empty()) {
        DeleteCachedBufferById(dirtyBufferList_.front());
        dirtyBufferList_.pop_front();
        count--;
        if (count <= 0) {
            return;
        }
    }

    for (auto&& ele : cachedBufferMap_) {
        ele.second.isDeleting = true;
        // we don't have to do anything
        count--;
        if (count <= 0) {
            break;
        }
    }
}

void AVBufferQueueImpl::DeleteCachedBufferById(uint64_t uniqueId_)
{
    auto it = cachedBufferMap_.find(uniqueId_);
    if (it != cachedBufferMap_.end()) {
        cachedBufferMap_.erase(it);
    }
}

Status AVBufferQueueImpl::CheckConfig(const AVBufferConfig& config)
{
    if (config.memoryType == MemoryType::UNKNOWN_MEMORY) {
        MEDIA_LOG_E("unknown memory type not support");
        return Status::ERROR_UNEXPECTED_MEMORY_TYPE;
    }

    // memoryType_初始化之后将无法改变。
    if (memoryType_ != MemoryType::UNKNOWN_MEMORY && config.memoryType != memoryType_) {
        MEDIA_LOG_E("config memory type (%hhu) != buffer queue memory type (%hhu)", config.memoryType, memoryType_);
        return Status::ERROR_UNEXPECTED_MEMORY_TYPE;
    }

    if (memoryType_ == MemoryType::UNKNOWN_MEMORY) {
        memoryType_ = config.memoryType;
    }

    return Status::OK;
}

bool AVBufferQueueImpl::wait_for(std::unique_lock<std::mutex>& lock, int32_t timeoutMs)
{
    MEDIA_LOG_D("wait for free buffer, timeout = %d", timeoutMs);
    if (timeoutMs > 0) {
       return requestCondition.wait_for(
           lock, std::chrono::milliseconds(timeoutMs), [this]() {
                   return !freeBufferList_.empty() || (GetCachedBufferCount() < GetQueueSize());
           });
    } else if (timeoutMs < 0) {
        requestCondition.wait(lock);
    }
    return true;
}

Status AVBufferQueueImpl::RequestBuffer(
        std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config, int32_t timeoutMs)
{
    auto configCopy = config;
    if (config.memoryType == MemoryType::UNKNOWN_MEMORY) {
        configCopy.memoryType = memoryType_;
    }

    // check param
    std::unique_lock<std::mutex> lock(queueMutex_);
    auto ret = CheckConfig(configCopy);
    if (ret != Status::OK) {
        MEDIA_LOG_E("Request CheckConfig failed");
        return ret;
    }

    // dequeue from free list
    ret = PopFromFreeBufferList(buffer, configCopy);
    if (ret == Status::OK) {
        return RequestReuseBuffer(buffer, configCopy);
    }

    // check queue size
    if (GetCachedBufferCount() >= GetQueueSize()) {
        if (!wait_for(lock, timeoutMs)) {
            MEDIA_LOG_W("request wait timeout");
            return Status::ERROR_WAIT_TIMEOUT;
        }

        // 被条件唤醒后，再次尝试从freeBufferList中取buffer
        ret = PopFromFreeBufferList(buffer, configCopy);
        if (ret == Status::OK) {
            return RequestReuseBuffer(buffer, configCopy);
        } else if (GetCachedBufferCount() >= GetQueueSize()) {
            MEDIA_LOG_E("all buffer are using");
            return Status::ERROR_NO_FREE_BUFFER;
        }
    }

    ret = AllocBuffer(buffer, configCopy);
    if (ret == Status::OK) {
        cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_REQUESTED;
        MEDIA_LOG_I("Success alloc Buffer id: %llu" , buffer->GetUniqueId());
    } else {
        MEDIA_LOG_E("Fail to alloc buffer");
    }

    return ret;
}

void AVBufferQueueImpl::InsertFreeBufferInOrder(uint64_t uniqueId) {
    for (auto it = freeBufferList_.begin(); it != freeBufferList_.end(); it++) {
        if ((*it != uniqueId) &&
                (cachedBufferMap_[*it].config.capacity >= cachedBufferMap_[uniqueId].config.capacity)) {
            freeBufferList_.insert(it, uniqueId);
            return;
        }
    }
    freeBufferList_.emplace_back(uniqueId);
}

Status AVBufferQueueImpl::CancelBuffer(uint64_t uniqueId)
{
    if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
        MEDIA_LOG_E("uniqueId(%llu) not found in cache", uniqueId);
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_REQUESTED &&
        cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
        MEDIA_LOG_E("uniqueId(%llu) state is not AVBUFFER_STATE_REQUESTED or AVBUFFER_STATE_PUSHED", uniqueId);
        return Status::ERROR_INVALID_BUFFER_STATE;
    }

    InsertFreeBufferInOrder(uniqueId);

    cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RELEASED;

    requestCondition.notify_all();

    MEDIA_LOG_D("cancel buffer id = %llu", uniqueId);

    return Status::OK;
}

Status AVBufferQueueImpl::PushBuffer(uint64_t uniqueId, bool available)
{
    std::shared_ptr<AVBuffer> buffer = nullptr;
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            MEDIA_LOG_E("uniqueId(%llu) not found in cache", uniqueId);
            return Status::ERROR_INVALID_BUFFER_ID;
        }

        auto& ele = cachedBufferMap_[uniqueId];
        if (ele.isDeleting) {
            DeleteCachedBufferById(uniqueId);
            MEDIA_LOG_D("delete push buffer uniqueId(%llu)", uniqueId);
            return Status::OK;
        }

        if (ele.state != AVBUFFER_STATE_REQUESTED &&
            ele.state != AVBUFFER_STATE_ATTACHED) {
            MEDIA_LOG_E("push buffer(%llu) on error state(%d)", uniqueId, ele.state);
            return Status::ERROR_INVALID_BUFFER_STATE;
        }

        if (available) {
            ele.state = AVBUFFER_STATE_PUSHED;
            buffer = cachedBufferMap_[uniqueId].buffer;
        }
    }

    if (available) {
        std::lock_guard<std::mutex> lockGuard(brokerListenerMutex_);
        if (brokerListener_ != nullptr) {
            brokerListener_->OnBufferFilled(buffer);
            return Status::OK;
        }
    }

    return ReturnBuffer(uniqueId, available);
}

Status AVBufferQueueImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return PushBuffer(buffer->GetUniqueId(), available);
}

Status AVBufferQueueImpl::ReturnBuffer(uint64_t uniqueId, bool available)
{
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            MEDIA_LOG_E("uniqueId(%llu) not found in cache", uniqueId);
            return Status::ERROR_INVALID_BUFFER_ID;
        }

        if (cachedBufferMap_[uniqueId].isDeleting) {
            DeleteCachedBufferById(uniqueId);
            MEDIA_LOG_D("delete return buffer uniqueId(%llu)", uniqueId);
            return Status::OK;
        }

        if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
            MEDIA_LOG_E("return on error state(%d)", cachedBufferMap_[uniqueId].state);
            return Status::ERROR_INVALID_BUFFER_STATE;
        }

        if (!available) {
            NOK_RETURN(CancelBuffer(uniqueId));
        } else {
            auto& config = cachedBufferMap_[uniqueId].buffer->GetConfig();
            bool isEosBuffer = cachedBufferMap_[uniqueId].buffer->flag_ & (uint32_t)(Plugin::AVBufferFlag::EOS);
            if (!isEosBuffer) {
                FALSE_RETURN_V(config.size > 0, Status::ERROR_INVALID_BUFFER_SIZE);
            }
            cachedBufferMap_[uniqueId].config = config;
            cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RETURNED;
            dirtyBufferList_.push_back(uniqueId);
        }
    }

    if (!available) {
        std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
        if (producerListener_ != nullptr) {
            producerListener_->OnBufferAvailable();
        }
        return Status::OK;
    }

    std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
    if (consumerListener_ == nullptr) {
        MEDIA_LOG_E("has no consumer listener");
        return Status::ERROR_NO_CONSUMER_LISTENER;
    }
    consumerListener_->OnBufferAvailable();

    return Status::OK;
}

Status AVBufferQueueImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool available)
{
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return ReturnBuffer(buffer->GetUniqueId(), available);
}

Status AVBufferQueueImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled) {
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    auto config = buffer->GetConfig();
    auto uniqueId = buffer->GetUniqueId();
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        auto ret = CheckConfig(config);
        if (ret != Status::OK) {
            return ret;
        }

        AVBufferElement ele = {
                .config = config,
                .state = AVBUFFER_STATE_ATTACHED,
                .isDeleting = false,
                .buffer = buffer
        };

        auto cachedCount = GetCachedBufferCount();
        auto queueSize = GetQueueSize();
        if (cachedCount >= queueSize) {
            auto validCount = static_cast<uint32_t>(dirtyBufferList_.size() + freeBufferList_.size());
            auto toBeDeleteCount = cachedCount - queueSize;
            // 这里表示有可以删除的buffer，或者
            if (validCount > toBeDeleteCount) {
                // 在什么场景下需要在此处删除buffer？
                DeleteBuffers(toBeDeleteCount + 1); // 多删除一个，用于attach当前buffer
                cachedBufferMap_[uniqueId] = ele;
                MEDIA_LOG_I("uniqueId(%llu) attached with delete", uniqueId);
            } else {
                MEDIA_LOG_E("attach failed, out of range");
                return Status::ERROR_OUT_OF_RANGE;
            }
        } else {
            cachedBufferMap_[uniqueId] = ele;
            MEDIA_LOG_I("uniqueId(%llu) attached without delete", uniqueId);
        }
    }

    if (isFilled) {
        auto ret = PushBuffer(uniqueId, isFilled);
        if (ret != Status::OK) {
            // PushBuffer失败，强制Detach
            DetachBuffer(uniqueId, true);
        }
        return ret;
    }

    return ReleaseBuffer(uniqueId);
}

Status AVBufferQueueImpl::DetachBuffer(uint64_t uniqueId, bool force)
{
    if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
        MEDIA_LOG_W("can not find buffer(%llu) to detach", uniqueId);
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    const auto& ele = cachedBufferMap_[uniqueId];

    if (!force) {
        // 只有生产者或消费者在获取到buffer后才能detach
        if (ele.state == AVBUFFER_STATE_REQUESTED) {
            MEDIA_LOG_D("detach buffer(%llu) on state requested", uniqueId);
        } else if (ele.state == AVBUFFER_STATE_ACQUIRED) {
            MEDIA_LOG_D("detach buffer(%llu) on state acquired", uniqueId);
        } else {
            MEDIA_LOG_W("can not detach buffer(%llu) on state(%d)", uniqueId, ele.state);
            return Status::ERROR_INVALID_BUFFER_STATE;
        }
    }

    cachedBufferMap_.erase(uniqueId);

    return Status::OK;
}

Status AVBufferQueueImpl::DetachBuffer(uint64_t uniqueId)
{
    std::lock_guard<std::mutex> lockGuard(queueMutex_);
    return DetachBuffer(uniqueId, false);
}

Status AVBufferQueueImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return DetachBuffer(buffer->GetUniqueId());
}

Status AVBufferQueueImpl::AcquireBuffer(std::shared_ptr<AVBuffer>& buffer)
{
    std::lock_guard<std::mutex> lockGuard(queueMutex_);
    auto ret = PopFromDirtyBufferList(buffer);
    if (ret != Status::OK) {
        MEDIA_LOG_E("acquire buffer failed");
        return ret;
    }

    cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_ACQUIRED;
    return Status::OK;
}

Status AVBufferQueueImpl::ReleaseBuffer(uint64_t uniqueId)
{
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            MEDIA_LOG_E("release buffer(%llu) not in cache", uniqueId);
            return Status::ERROR_INVALID_BUFFER_ID;
        }

        cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RELEASED;
        if (cachedBufferMap_[uniqueId].isDeleting) {
            DeleteCachedBufferById(uniqueId);
            return Status::OK;
        }

        InsertFreeBufferInOrder(uniqueId);

        requestCondition.notify_all();
    }

    // 注意：此时通知生产者有buffer可用，但实际有可能已经被request wait的生产者获取
    std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
    if (producerListener_ != nullptr) {
        producerListener_->OnBufferAvailable();
    }

    return Status::OK;
}

Status AVBufferQueueImpl::ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer)
{
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return ReleaseBuffer(buffer->GetUniqueId());
}

Status AVBufferQueueImpl::SetBrokerListener(sptr<IBrokerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(brokerListenerMutex_);
    brokerListener_ = listener;

    return Status::OK;
}

Status AVBufferQueueImpl::SetProducerListener(sptr<IProducerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
    producerListener_ = listener;

    return Status::OK;
}

Status AVBufferQueueImpl::SetConsumerListener(sptr<IConsumerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
    consumerListener_ = listener;

    return Status::OK;
}

} // namespace Media
} // namespace OHOS
