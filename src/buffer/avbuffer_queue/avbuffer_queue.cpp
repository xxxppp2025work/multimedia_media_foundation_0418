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

namespace OHOS {
namespace Media {

std::shared_ptr<AVBufferQueue> AVBufferQueue::Create(int32_t size, MemoryType type, const std::string& name)
{
    sptr<Surface> surface = nullptr;
    return std::make_shared<AVBufferQueueImpl>(size, type, surface, name);
}

std::shared_ptr<AVBufferQueue> AVBufferQueue::Create(sptr<Surface>& surface, const std::string& name)
{
    return nullptr;
}

std::shared_ptr<AVBufferQueueProducer> AVBufferQueueImpl::GetProducer()
{
    std::lock_guard<std::mutex> lockGuard(producerCreatorMutex_);
    std::shared_ptr<AVBufferQueueProducerImpl> producer = nullptr;
    if (producer_.expired()) {
        auto shared_this = shared_from_this();
        producer = std::make_shared<AVBufferQueueProducerImpl>(shared_this);
        producer_ = producer;
    }

    return producer_.lock();
}

std::shared_ptr<AVBufferQueueConsumer> AVBufferQueueImpl::GetConsumer()
{
    std::lock_guard<std::mutex> lockGuard(consumerCreatorMutex_);
    std::shared_ptr<AVBufferQueueConsumerImpl> consumer = nullptr;
    if (consumer_.expired()) {
        auto shared_this = shared_from_this();
        consumer = std::make_shared<AVBufferQueueConsumerImpl>(shared_this);
        consumer_ = consumer;
    }
    return consumer_.lock();
}

sptr<AVBufferQueueProducer> AVBufferQueueImpl::GetRemoteProducer()
{
    std::lock_guard<std::mutex> lockGuard(producerCreatorMutex_);
    sptr<AVBufferQueueProducerImpl> producer = nullptr;
    if (remoteProducer_ == nullptr || remoteProducer_->GetSptrRefCount() <= 0) {
        auto shared_this = shared_from_this();
        producer = new AVBufferQueueProducerImpl(shared_this);
        remoteProducer_ = producer;
    }

    return remoteProducer_.promote();
}

sptr<AVBufferQueueConsumer> AVBufferQueueImpl::GetRemoteConsumer()
{
    std::lock_guard<std::mutex> lockGuard(consumerCreatorMutex_);
    sptr<AVBufferQueueConsumerImpl> consumer = nullptr;
    if (remoteConsumer_ == nullptr || remoteConsumer_->GetSptrRefCount() <= 0) {
        auto shared_this = shared_from_this();
        if (shared_this == nullptr) {
            LOG_E("shared_this is null")
            return nullptr;
        }
        consumer = new AVBufferQueueConsumerImpl(shared_this);
        remoteConsumer_ = consumer;
    }

    return remoteConsumer_.promote();
}

AVBufferQueueImpl::AVBufferQueueImpl(int32_t size, MemoryType type, sptr<Surface>& surface, const std::string& name):
        AVBufferQueue(), name_(name), surface_(surface), size_(size), memoryType_(type) {
    if (size_ > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
        size_ = AVBUFFER_QUEUE_MAX_QUEUE_SIZE;
    }
}

uint32_t AVBufferQueueImpl::GetQueueSize() const
{
    return size_;
}

Status AVBufferQueueImpl::SetQueueSize(uint32_t size)
{
    if (size <= 0) {
        LOG_E("size <= 0")
        return Status::ERROR_INVALID_BUFFER_SIZE;
    }

    if (size > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
        LOG_E("invalid queueSize[%{public}d] > AVBUFFER_QUEUE_MAX_QUEUE_SIZE[%{public}d]",
                      size, AVBUFFER_QUEUE_MAX_QUEUE_SIZE)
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
        LOG_W("dirty bufferList is empty")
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
        LOG_E("CreateAVBuffer failed")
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
        LOG_E("buffer is null")
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    auto uniqueId = buffer->GetUniqueId();
    if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
        LOG_E("can not find uniqueId in cachedBufferMap_")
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
            LOG_E("re alloc buffer failed")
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
    if (config.size <= 0) {
        LOG_E("config bufferSize <= 0")
        return Status::ERROR_INVALID_BUFFER_SIZE;
    }

    if (config.memoryType == MemoryType::UNKNOWN_MEMORY) {
        LOG_E("unknown memory type not support")
        return Status::ERROR_UNEXPECTED_MEMORY_TYPE;
    }

    // memoryType_初始化之后将无法改变。
    if (memoryType_ != MemoryType::UNKNOWN_MEMORY && config.memoryType != memoryType_) {
        LOG_E("config memory type (%s) != buffer queue memory type (%s)", config.memoryType, memoryType_)
        return Status::ERROR_UNEXPECTED_MEMORY_TYPE;
    }

    if (memoryType_ == MemoryType::UNKNOWN_MEMORY) {
        memoryType_ = config.memoryType;
    }

    return Status::OK;
}

bool AVBufferQueueImpl::wait_for(std::unique_lock<std::mutex>& lock, int32_t timeoutMs)
{
    LOG_D("wait for free buffer, timeout = %d", timeoutMs)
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
    {
        std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
        // 在消费者注册监听之前不允许请求生产者buffer，否则会出现丢数据
        if (consumerListener_ == nullptr) {
            LOG_E("consumerListener is null")
            return Status::ERROR_NO_CONSUMER_LISTENER;
        }
    }

    // check param
    std::unique_lock<std::mutex> lock(queueMutex_);
    auto ret = CheckConfig(config);
    if (ret != Status::OK) {
        LOG_E("Request CheckConfig failed")
        return ret;
    }

    // dequeue from free list
    ret = PopFromFreeBufferList(buffer, config);
    if (ret == Status::OK) {
        return RequestReuseBuffer(buffer, config);
    }

    // check queue size
    if (GetCachedBufferCount() >= GetQueueSize()) {
        if (!wait_for(lock, timeoutMs)) {
            LOG_W("request wait timeout")
            return Status::ERROR_WAIT_TIMEOUT;
        }

        // 被条件唤醒后，再次尝试从freeBufferList中取buffer
        ret = PopFromFreeBufferList(buffer, config);
        if (ret == Status::OK) {
            return RequestReuseBuffer(buffer, config);
        } else if (GetCachedBufferCount() >= GetQueueSize()) {
            // 这个分支是否能走到？
            LOG_E("all buffer are using, Queue id: %u", uniqueId_)
            return Status::ERROR_NO_FREE_BUFFER;
        }
    }

    ret = AllocBuffer(buffer, config);
    if (ret == Status::OK) {
        cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_REQUESTED;
        LOG_I("Success alloc Buffer id: %u" , uniqueId_)
    } else {
        LOG_E("Fail to alloc or map Buffer id: %u" uniqueId_)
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
        LOG_E("uniqueId(%u) not found in cache", uniqueId)
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_REQUESTED &&
        cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
        LOG_E("uniqueId(%u) state is not AVBUFFER_STATE_REQUESTED or AVBUFFER_STATE_PUSHED", uniqueId)
        return Status::ERROR_INVALID_BUFFER_STATE;
    }

    InsertFreeBufferInOrder(uniqueId);

    cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RELEASED;

    requestCondition.notify_all();

    LOG_D("buffer(%u) queue", uniqueId)

    return Status::OK;
}

Status AVBufferQueueImpl::PushBuffer(uint64_t uniqueId, bool cancel)
{
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            LOG_E("uniqueId(%u) not found in cache", uniqueId)
            return Status::ERROR_INVALID_BUFFER_ID;
        }

        auto& ele = cachedBufferMap_[uniqueId];
        if (ele.isDeleting) {
            DeleteCachedBufferById(uniqueId);
            LOG_D("delete push buffer uniqueId(%d)", uniqueId)
            return Status::OK;
        }

        if (ele.state != AVBUFFER_STATE_REQUESTED &&
            ele.state != AVBUFFER_STATE_ATTACHED) {
            LOG_E("push buffer(%u) on error state(%d)", uniqueId, ele.state)
            return Status::ERROR_INVALID_BUFFER_STATE;
        }

        if (ele.state == AVBUFFER_STATE_REQUESTED && cancel) {
            return CancelBuffer(uniqueId);
        }

        ele.state = AVBUFFER_STATE_PUSHED;
    }

    {
        std::lock_guard<std::mutex> lockGuard(bufferFilledListenerMutex_);
        if (brokerListener_ != nullptr) {
            brokerListener_->OnBufferFilled(cachedBufferMap_[uniqueId].buffer);
            return Status::OK;
        }
    }

    return ReturnBuffer(uniqueId, false);
}

Status AVBufferQueueImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
{
    if (buffer == nullptr) {
        LOG_E("buffer is null")
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return PushBuffer(buffer->GetUniqueId(), cancel);
}

Status AVBufferQueueImpl:: ReturnBufferWithoutNotify(uint64_t uniqueId, bool cancel)
{
    if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
        LOG_E("uniqueId(%u) not found in cache", uniqueId)
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    if (cachedBufferMap_[uniqueId].isDeleting) {
        DeleteCachedBufferById(uniqueId);
        LOG_D("delete return buffer uniqueId(%u)", uniqueId)
        return Status::OK;
    }

    if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
        LOG_E("return on error state(%u)", cachedBufferMap_[uniqueId].state)
        return Status::ERROR_INVALID_BUFFER_STATE;
    }

    if (cancel) {
        return CancelBuffer(uniqueId);
    }

    cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RETURNED;
    dirtyBufferList_.push_back(uniqueId);

    return Status::OK;
}

Status AVBufferQueueImpl::ReturnBuffer(uint64_t uniqueId, bool cancel)
{
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        auto ret = ReturnBufferWithoutNotify(uniqueId, cancel);
        if (cancel || ret != Status::OK) {
            return ret;
        }
    }

    std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
    if (consumerListener_ == nullptr) {
        LOG_E("has no consumer listener")
        return Status::ERROR_NO_CONSUMER_LISTENER;
    }
    consumerListener_->OnBufferAvailable();

    return Status::OK;
}

Status AVBufferQueueImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
{
    if (buffer == nullptr) {
        LOG_E("buffer is null")
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return ReturnBuffer(buffer->GetUniqueId(), cancel);
}

Status AVBufferQueueImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled) {
    if (buffer == nullptr) {
        LOG_E("buffer is null")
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
                LOG_I("uniqueId(%u) attached with delete", uniqueId)
            } else {
                LOG_E("attach failed, out of range")
                return Status::ERROR_OUT_OF_RANGE;
            }
        } else {
            cachedBufferMap_[uniqueId] = ele;
            LOG_I("uniqueId(%u) attached without delete", uniqueId)
        }
    }

    if (isFilled) {
        auto ret = PushBuffer(uniqueId, false);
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
        LOG_W("can not find buffer(%u) to detach", uniqueId)
        return Status::ERROR_INVALID_BUFFER_ID;
    }

    const auto& ele = cachedBufferMap_[uniqueId];

    if (!force) {
        // 只有生产者或消费者在获取到buffer后才能detach
        if (ele.state == AVBUFFER_STATE_REQUESTED) {
            LOG_D("detach buffer(%u) on state requested", uniqueId)
        } else if (ele.state == AVBUFFER_STATE_ACQUIRED) {
            LOG_D("detach buffer(%u) on state acquired", uniqueId)
        } else {
            LOG_W("can not detach buffer(%u) on state(%d)", uniqueId, ele.state)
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
        LOG_E("buffer is null")
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return DetachBuffer(buffer->GetUniqueId());
}

Status AVBufferQueueImpl::AcquireBuffer(std::shared_ptr<AVBuffer>& buffer)
{
    std::lock_guard<std::mutex> lockGuard(queueMutex_);
    auto ret = PopFromDirtyBufferList(buffer);
    if (ret != Status::OK) {
        LOG_E("acquire buffer failed")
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
            LOG_E("release buffer(%u) not in cache", uniqueId)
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
        LOG_E("buffer is null")
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    return ReleaseBuffer(buffer->GetUniqueId());
}

Status AVBufferQueueImpl::SetBufferFilledListener(sptr<IBrokerListener>& listener)
{
    std::lock_guard<std::mutex> lockGuard(bufferFilledListenerMutex_);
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
