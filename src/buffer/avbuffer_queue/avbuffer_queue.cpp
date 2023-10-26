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

#include "avbuffer_queue_impl.h"
#include "avbuffer_queue_producer_impl.h"
#include "avbuffer_queue_consumer_impl.h"

namespace OHOS::Media {
    std::shared_ptr<AVBufferQueue> AVBufferQueue::Create(int32_t size, MemoryType type, const std::string& name)
    {
        return std::make_shared<AVBufferQueueImpl>(size, type, name);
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

    AVBufferQueueImpl::AVBufferQueueImpl(int32_t size, MemoryType type, const std::string &name):
            AVBufferQueue(), name_(name), size_(size), memoryType_(type)
    {
        if (size_ > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
            size_ = AVBUFFER_QUEUE_MAX_QUEUE_SIZE;
        }
    }

    uint32_t AVBufferQueueImpl::GetQueueSize() const
    {
        return size_;
    }

    int32_t AVBufferQueueImpl::SetQueueSize(uint32_t size)
    {
        if (size <= 0) {
            MEDIA_LOG_E("queue size (%{public}d) <= 0", size);
            return -1;
        }

        if (size > AVBUFFER_QUEUE_MAX_QUEUE_SIZE) {
            MEDIA_LOG_E("invalid queueSize[%{public}d] > AVBUFFER_QUEUE_MAX_QUEUE_SIZE[%{public}d]",
                          size, AVBUFFER_QUEUE_MAX_QUEUE_SIZE);
            return -1;
        }

        if (size > size_) {
            size_ = size;
            requestCondition.notify_all();
        } else {
            DeleteBuffers(size_ - size);
            size_ = size;
        }

        return 0;
    }

    uint32_t AVBufferQueueImpl::GetCachedBufferCount() const
    {
        // 确保cachedBufferMap_.size()不会超过MAX_INT32
        return static_cast<uint32_t>(cachedBufferMap_.size());
    }

    int32_t AVBufferQueueImpl::PopFromFreeBufferList(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
    {
        for (auto it = freeBufferList_.begin(); it != freeBufferList_.end(); it++) {
            if (config <= cachedBufferMap_[*it].config) {
                buffer = cachedBufferMap_[*it].buffer;
                freeBufferList_.erase(it);
                return 0;
            }
        }

        if (freeBufferList_.empty()) {
            buffer = nullptr;
            // 没有可以重用的freeBuffer
            return -1;
        }

        buffer = cachedBufferMap_[freeBufferList_.front()].buffer;
        freeBufferList_.pop_front();
        // 需要重新分配AVBuffer
        return 0;
    }

    int32_t AVBufferQueueImpl::PopFromDirtyBufferList(std::shared_ptr<AVBuffer>& buffer)
    {
        if (dirtyBufferList_.empty()) {
            LOG_W("dirty bufferList is empty")
            return -1;
        }

        buffer = cachedBufferMap_[dirtyBufferList_.front()].buffer;
        dirtyBufferList_.pop_front();
        return 0;
    }

    int32_t AVBufferQueueImpl::AllocBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
    {
        auto bufferImpl = AVBuffer::CreateAVBuffer(config);
        if (bufferImpl == nullptr) {
            MEDIA_LOG_E("CreateAVBuffer failed");
            return -1;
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

        return 0;
    }

    int32_t AVBufferQueueImpl::RequestReuseBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config)
    {
        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        auto uniqueId = buffer->GetUniqueId();
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            MEDIA_LOG_E("can not find uniqueId in cachedBufferMap_");
            return -1;
        }

        if (config <= cachedBufferMap_[uniqueId].config) {
            // 不需要重新分配，直接更新buffer大小
            cachedBufferMap_[uniqueId].config.size = config.size;
        } else {
            // 重新分配
            DeleteCachedBufferById(uniqueId);
            if (AllocBuffer(buffer, config) != 0) {
                MEDIA_LOG_E("realloc buffer failed");
                return -1;
            }
        }

        // 注意这里的uniqueId可能因为重新分配buffer而更新，所以需要再次获取
        cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_REQUESTED;

        return 0;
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
            deletingBufferList_.push_back(uniqueId_);
        }
    }

    int32_t AVBufferQueueImpl::CheckConfig(const AVBufferConfig& config)
    {
        if (config.size <= 0) {
            MEDIA_LOG_E("config bufferSize <= 0");
            return -1;
        }

        if (config.memoryType == MemoryType::UNKNOWN_MEMORY) {
            MEDIA_LOG_E("unknown memory type not support");
            return -1;
        }

        // memoryType_初始化之后将无法改变。
        if (memoryType_ != MemoryType::UNKNOWN_MEMORY && config.memoryType != memoryType_) {
            MEDIA_LOG_E("config memory type (%s) != buffer queue memory type (%s)", config.memoryType, memoryType_);
            return -1;
        }

        if (memoryType_ == MemoryType::UNKNOWN_MEMORY) {
            memoryType_ = config.memoryType;
        }

        return 0;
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

    int32_t AVBufferQueueImpl::RequestBuffer(
            std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config, int32_t timeoutMs)
    {
        {
            std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
            // 在消费者注册监听之前不允许请求生产者buffer，否则会出现丢数据
            if (consumerListener_ == nullptr) {
                MEDIA_LOG_E("consumerListener is null");
                return -1;
            }
        }

        // check param
        std::unique_lock<std::mutex> lock(queueMutex_);
        int32_t ret = CheckConfig(config);
        if (ret != 0) {
            MEDIA_LOG_E("Request CheckConfig failed");
            return ret;
        }

        // dequeue from free list
        ret = PopFromFreeBufferList(buffer, config);
        if (ret == 0) {
            return RequestReuseBuffer(buffer, config);
        }

        // check queue size
        if (GetCachedBufferCount() >= GetQueueSize()) {
            if (!wait_for(lock, timeoutMs)) {
                LOG_W("request wait timeout")
                return -1;
            }

            // 被条件唤醒后，再次尝试从freeBufferList中取buffer
            ret = PopFromFreeBufferList(buffer, config);
            if (ret == 0) {
                return RequestReuseBuffer(buffer, config);
            } else if (GetCachedBufferCount() >= GetQueueSize()) {
                // 这个分支是否能走到？
                MEDIA_LOG_E("all buffer are using, Queue id: %{public}" PRIu64, uniqueId_);
                return -1;
            }
        }

        ret = AllocBuffer(buffer, config);
        if (ret == 0) {
            cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_REQUESTED;
            LOG_I("Success alloc Buffer[%{public}d %{public}d] id: %{public}d id: %{public}" PRIu64, config.width,
                    config.height, retval.sequence, uniqueId_)
        } else {
            MEDIA_LOG_E("Fail to alloc or map Buffer[%{public}d %{public}d] ret: %{public}d, id: %{public}" PRIu64,
                    config.width, config.height, ret, uniqueId_);
        }

        return ret;
    }

    int32_t AVBufferQueueImpl::CancelBuffer(uint64_t uniqueId)
    {
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            MEDIA_LOG_E("uniqueId(%u) not found in cache", uniqueId);
            return -1;
        }

        if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_REQUESTED &&
            cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
            MEDIA_LOG_E("uniqueId(%u) state is not AVBUFFER_STATE_REQUESTED or AVBUFFER_STATE_PUSHED", uniqueId);
            return -1;
        }

        // 按bufferCapacity升序插入freeBufferList_
        freeBufferList_.insert(
            std::lower_bound(freeBufferList_.begin(), freeBufferList_.end(), uniqueId,
                             [this](const uint64_t first, uint64_t second) {
                                        return cachedBufferMap_[first].config.capacity <
                                                cachedBufferMap_[second].config.capacity;
                                    }), uniqueId);

        cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RELEASED;

        requestCondition.notify_all();

        LOG_D("buffer(%u) queue", uniqueId)

        return 0;
    }

    int32_t AVBufferQueueImpl::PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
    {
        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        auto uniqueId = buffer->GetUniqueId();
        {
            std::lock_guard<std::mutex> lockGuard(queueMutex_);
            if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
                MEDIA_LOG_E("uniqueId(%u) not found in cache", uniqueId);
                return -1;
            }

            auto& ele = cachedBufferMap_[uniqueId];
            if (ele.isDeleting) {
                DeleteCachedBufferById(uniqueId);
                LOG_D("delete push buffer uniqueId(%d)", uniqueId)
                return 0;
            }

            if (ele.state != AVBUFFER_STATE_REQUESTED &&
                ele.state != AVBUFFER_STATE_ATTACHED) {
                MEDIA_LOG_E("push buffer(%u) on error state(%d)", uniqueId, ele.state);
                return -1;
            }

            if (ele.state == AVBUFFER_STATE_REQUESTED && cancel) {
                return CancelBuffer(uniqueId);
            }

            ele.state = AVBUFFER_STATE_PUSHED;
        }

        {
            std::lock_guard<std::mutex> lockGuard(bufferFilledListenerMutex_);
            if (bufferFilledListener_ != nullptr) {
                bufferFilledListener_->OnBufferFilled(cachedBufferMap_[uniqueId].buffer);
                return 0;
            }
        }

        return ReturnBuffer(buffer, false);
    }

    int32_t AVBufferQueueImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel)
    {
        {
            std::lock_guard<std::mutex> lockGurad(consumerCreatorMutex_);
            if (consumer_.expired()) {
                MEDIA_LOG_E("has no consumer");
                return -1;
            }
        }

        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        std::shared_ptr<IAVBufferAvailableListener> consumerListener = nullptr;
        auto uniqueId = buffer->GetUniqueId();
        {
            std::lock_guard<std::mutex> lockGuard(queueMutex_);
            if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
                MEDIA_LOG_E("uniqueId(%u) not found in cache", uniqueId);
                return -1;
            }

            if (cachedBufferMap_[uniqueId].isDeleting) {
                DeleteCachedBufferById(uniqueId);
                LOG_D("delete return buffer uniqueId(%u)", uniqueId)
                return 0;
            }

            if (cachedBufferMap_[uniqueId].state != AVBUFFER_STATE_PUSHED) {
                MEDIA_LOG_E("return on error state(%u)", cachedBufferMap_[uniqueId].state);
                return -1;
            }

            if (cancel) {
                return CancelBuffer(uniqueId);
            }

            {
                std::lock_guard<std::mutex> innerLockGuard(consumerListenerMutex_);
                if (consumerListener_ == nullptr) {
                    MEDIA_LOG_E("has no consumer listener");
                    return -1;
                }
            }

            cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RETURNED;
            dirtyBufferList_.push_back(uniqueId);
        }

        auto shared_this = std::dynamic_pointer_cast<AVBufferQueue>(shared_from_this());
        consumerListener->OnBufferAvailable(shared_this);

        return 0;
    }

    int32_t AVBufferQueueImpl::AttachBuffer(std::shared_ptr<AVBuffer>& buffer)
    {
        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        auto config = buffer->GetConfig();

        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        auto ret = CheckConfig(config);
        if (ret != 0) {
            return ret;
        }

        AVBufferElement ele = {
            .config = config,
            .state = AVBUFFER_STATE_ATTACHED,
            .isDeleting = false,
            .buffer = buffer
        };

        auto uniqueId = buffer->GetUniqueId();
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
                MEDIA_LOG_E("attach failed, out of range");
                return -1;
            }
        } else {
            cachedBufferMap_[uniqueId] = ele;
            LOG_I("uniqueId(%u) attached without delete", uniqueId)
        }

        return 0;
    }

    int32_t AVBufferQueueImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& buffer)
    {
        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        auto uniqueId = buffer->GetUniqueId();

        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
            LOG_W("can not find buffer(%u) to detach", uniqueId)
            return -1;
        }

        const auto& ele = cachedBufferMap_[uniqueId];

        // 只有生产者或消费者在获取到buffer后才能detach
        if (ele.state == AVBUFFER_STATE_REQUESTED) {
            LOG_D("detach buffer(%u) on state requested", uniqueId)
        } else if (ele.state == AVBUFFER_STATE_ACQUIRED) {
            LOG_D("detach buffer(%u) on state acquired", uniqueId)
        } else {
            LOG_W("can not detach buffer(%u) on state(%d)", uniqueId, ele.state)
            return -1;
        }

        cachedBufferMap_.erase(uniqueId);

        return 0;
    }

    int32_t AVBufferQueueImpl::AcquireBuffer(std::shared_ptr<AVBuffer>& buffer)
    {
        std::lock_guard<std::mutex> lockGuard(queueMutex_);
        auto ret = PopFromDirtyBufferList(buffer);
        if (ret != 0) {
            MEDIA_LOG_E("acquire buffer failed");
            return ret;
        }

        cachedBufferMap_[buffer->GetUniqueId()].state = AVBUFFER_STATE_ACQUIRED;
        return 0;
    }

    int32_t AVBufferQueueImpl::ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer)
    {
        if (buffer == nullptr) {
            MEDIA_LOG_E("buffer is null");
            return -1;
        }

        auto uniqueId = buffer->GetUniqueId();
        {
            std::lock_guard<std::mutex> lockGuard(queueMutex_);
            if (cachedBufferMap_.find(uniqueId) == cachedBufferMap_.end()) {
                MEDIA_LOG_E("release buffer(%u) not in cache", uniqueId);
                return -1;
            }

            cachedBufferMap_[uniqueId].state = AVBUFFER_STATE_RELEASED;
            if (cachedBufferMap_[uniqueId].isDeleting) {
                DeleteCachedBufferById(uniqueId);
                return 0;
            }
            requestCondition.notify_all();
        }

        // 注意：此时通知生产者有buffer可用，但实际有可能已经被request wait的生产者获取
        std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
        if (producerListener_ != nullptr) {
            auto shared_this = std::dynamic_pointer_cast<AVBufferQueue>(shared_from_this());
            producerListener_->OnBufferAvailable(shared_this);
        }

        return 0;
    }

    int32_t AVBufferQueueImpl::SetBufferFilledListener(std::shared_ptr<IAVBufferFilledListener>& listener)
    {
        std::lock_guard<std::mutex> lockGuard(bufferFilledListenerMutex_);
        bufferFilledListener_ = listener;

        return 0;
    }

    int32_t AVBufferQueueImpl::SetProducerListener(std::shared_ptr<IAVBufferAvailableListener>& listener)
    {
        std::lock_guard<std::mutex> lockGuard(producerListenerMutex_);
        producerListener_ = listener;

        return 0;
    }

    int32_t AVBufferQueueImpl::SetConsumerListener(std::shared_ptr<IAVBufferAvailableListener>& listener)
    {
        std::lock_guard<std::mutex> lockGuard(consumerListenerMutex_);
        consumerListener_ = listener;

        return 0;
    }
}
