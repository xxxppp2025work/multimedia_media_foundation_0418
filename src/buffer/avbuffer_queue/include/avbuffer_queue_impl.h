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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_IMPL_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_IMPL_H

#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include <mutex>
#include <condition_variable>
#include "avbuffer_queue.h"
#include "avbuffer_queue_define.h"
#include "avbuffer_queue_producer.h"
#include "avbuffer_queue_consumer.h"

namespace OHOS::Media {
    using AVBufferState = enum AVBufferState {
        AVBUFFER_STATE_RELEASED,
        AVBUFFER_STATE_REQUESTED,
        AVBUFFER_STATE_PUSHED,
        AVBUFFER_STATE_RETURNED,
        AVBUFFER_STATE_ACQUIRED,
        AVBUFFER_STATE_ATTACHED,
    };

    using AVBufferElement = struct AVBufferElement {
        AVBufferConfig config;
        AVBufferState state;
        bool isDeleting;
        std::shared_ptr<AVBuffer> buffer;
    };

    class AVBufferQueueProducerImpl;
    class AVBufferQueueConsumerImpl;

    // 当前调试版本，错误码统一用int32_t表示，0表示返回正确，非0表示返回错误。
class AVBufferQueueImpl: public AVBufferQueue,
    public std::enable_shared_from_this<AVBufferQueueImpl> {
    public:
        AVBufferQueueImpl(int32_t size, MemoryType type, const std::string &name);
        ~AVBufferQueueImpl() override = default;
        AVBufferQueueImpl(const AVBufferQueueImpl&) = delete;
        AVBufferQueueImpl operator=(const AVBufferQueueImpl&) = delete;

        std::shared_ptr<AVBufferQueueProducer> GetProducer() override;
        std::shared_ptr<AVBufferQueueConsumer> GetConsumer() override;

        uint32_t GetQueueSize() const override;
        int32_t SetQueueSize(uint32_t size) override;

        virtual int32_t RequestBuffer(std::shared_ptr<AVBuffer>& buffer,
                              const AVBufferConfig& config, int32_t timeoutMs);
        virtual int32_t PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel);
        virtual int32_t ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel);

        virtual int32_t AttachBuffer(std::shared_ptr<AVBuffer>& buffer);
        virtual int32_t DetachBuffer(const std::shared_ptr<AVBuffer>& buffer);

        virtual int32_t AcquireBuffer(std::shared_ptr<AVBuffer>& buffer);
        virtual int32_t ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer);

        virtual int32_t SetBufferFilledListener(std::shared_ptr<IAVBufferFilledListener>& listener);
        virtual int32_t SetProducerListener(std::shared_ptr<IAVBufferAvailableListener>& listener);
        virtual int32_t SetConsumerListener(std::shared_ptr<IAVBufferAvailableListener>& listener);

        // protected中的成员变量本来是留给子类AVBufferQueueSurfaceWrapper使用的
    protected:
        std::string name_;
        std::weak_ptr<AVBufferQueueProducerImpl> producer_;
        std::weak_ptr<AVBufferQueueConsumerImpl> consumer_;
        std::mutex producerCreatorMutex_;
        std::mutex consumerCreatorMutex_;

        std::map<uint64_t, AVBufferElement> cachedBufferMap_;

        std::mutex queueMutex_;

        explicit AVBufferQueueImpl(const std::string& name):
                name_(name), size_(0), memoryType_(MemoryType::UNKNOWN_MEMORY) { }

    private:
        uint32_t size_;
        MemoryType memoryType_;

        std::list<uint64_t> freeBufferList_;  // 记录已分配的且处于空闲状态的buffer uniqueId，按bufferSize升序排列
        std::list<uint64_t> dirtyBufferList_;
        std::list<uint64_t> deletingBufferList_;

        std::shared_ptr<IAVBufferFilledListener> bufferFilledListener_;
        std::shared_ptr<IAVBufferAvailableListener> producerListener_;
        std::shared_ptr<IAVBufferAvailableListener> consumerListener_;

        std::mutex producerListenerMutex_;
        std::mutex consumerListenerMutex_;
        std::mutex bufferFilledListenerMutex_;

        std::condition_variable requestCondition;

        int32_t CheckConfig(const AVBufferConfig& config);

        bool wait_for(std::unique_lock<std::mutex>& lock, int32_t timeoutMs);

        uint32_t GetCachedBufferCount() const;
        int32_t RequestReuseBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
        int32_t CancelBuffer(uint64_t uniqueId);
        int32_t PopFromFreeBufferList(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
        int32_t PopFromDirtyBufferList(std::shared_ptr<AVBuffer>& buffer);
        int32_t AllocBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);


        void DeleteBuffers(uint32_t count);
        void DeleteCachedBufferById(uint64_t uniqueId_);
    };
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_IMPL_H
