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
#include "buffer/avbuffer_queue.h"
#include "buffer/avbuffer_queue_define.h"
#include "buffer/avbuffer_queue_producer.h"
#include "buffer/avbuffer_queue_consumer.h"

namespace OHOS {
namespace Media {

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
class AVBufferQueueImpl: public AVBufferQueue, public std::enable_shared_from_this<AVBufferQueueImpl> {
public:
    AVBufferQueueImpl(int32_t size, MemoryType type, sptr<Surface>& surface, const std::string &name);
    ~AVBufferQueueImpl() override = default;
    AVBufferQueueImpl(const AVBufferQueueImpl&) = delete;
    AVBufferQueueImpl operator=(const AVBufferQueueImpl&) = delete;

    std::shared_ptr<AVBufferQueueProducer> GetProducer() override;
    std::shared_ptr<AVBufferQueueConsumer> GetConsumer() override;

    sptr<AVBufferQueueProducer> GetRemoteProducer() override;
    sptr<AVBufferQueueConsumer> GetRemoteConsumer() override;

    uint32_t GetQueueSize() const override;
    Status SetQueueSize(uint32_t size) override;

    virtual Status RequestBuffer(std::shared_ptr<AVBuffer>& buffer,
                          const AVBufferConfig& config, int32_t timeoutMs);
    virtual Status PushBuffer(uint64_t uniqueId, bool cancel);
    virtual Status PushBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel);
    virtual Status ReturnBuffer(uint64_t uniqueId, bool cancel);
    virtual Status ReturnBuffer(const std::shared_ptr<AVBuffer>& buffer, bool cancel);

    virtual Status AttachBuffer(std::shared_ptr<AVBuffer>& buffer, bool isFilled);
    virtual Status DetachBuffer(uint64_t uniqueId);
    virtual Status DetachBuffer(const std::shared_ptr<AVBuffer>& buffer);

    virtual Status AcquireBuffer(std::shared_ptr<AVBuffer>& buffer);
    virtual Status ReleaseBuffer(const std::shared_ptr<AVBuffer>& buffer);

    virtual Status SetBufferFilledListener(sptr<IBrokerListener>& listener);
    virtual Status SetProducerListener(sptr<IProducerListener>& listener);
    virtual Status SetConsumerListener(sptr<IConsumerListener>& listener);

protected:
    std::string name_;
    sptr<Surface> surface_;
    std::weak_ptr<AVBufferQueueProducerImpl> producer_;
    std::weak_ptr<AVBufferQueueConsumerImpl> consumer_;
    wptr<AVBufferQueueProducerImpl> remoteProducer_;
    wptr<AVBufferQueueConsumerImpl> remoteConsumer_;
	
    std::mutex producerCreatorMutex_;
    std::mutex consumerCreatorMutex_;

    std::map<uint64_t, AVBufferElement> cachedBufferMap_;

    std::mutex queueMutex_;

private:
    uint32_t size_;
    MemoryType memoryType_;

    std::list<uint64_t> freeBufferList_;  // 记录已分配的且处于空闲状态的buffer uniqueId，按bufferSize升序排列
    std::list<uint64_t> dirtyBufferList_;

    sptr<IBrokerListener> brokerListener_;
    sptr<IProducerListener> producerListener_;
    sptr<IConsumerListener> consumerListener_;

    std::mutex producerListenerMutex_;
    std::mutex consumerListenerMutex_;
    std::mutex bufferFilledListenerMutex_;

    std::condition_variable requestCondition;

    Status CheckConfig(const AVBufferConfig& config);

    bool wait_for(std::unique_lock<std::mutex>& lock, int32_t timeoutMs);

    uint32_t GetCachedBufferCount() const;
    Status RequestReuseBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
    void InsertFreeBufferInOrder(uint64_t uniqueId);
    Status CancelBuffer(uint64_t uniqueId);
    Status ReturnBufferWithoutNotify(uint64_t uniqueId, bool cancel);
    Status DetachBuffer(uint64_t uniqueId, bool force);
    Status ReleaseBuffer(uint64_t uniqueId);
    Status PopFromFreeBufferList(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
    Status PopFromDirtyBufferList(std::shared_ptr<AVBuffer>& buffer);
    Status AllocBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);

    void DeleteBuffers(uint32_t count);
    void DeleteCachedBufferById(uint64_t uniqueId_);
};

class AVBufferQueueSurfaceWrapper: public AVBufferQueueImpl {
public:
    AVBufferQueueSurfaceWrapper(sptr<Surface>& surface, const std::string& name);

    sptr<Surface> GetSurface();
};

} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_IMPL_H
