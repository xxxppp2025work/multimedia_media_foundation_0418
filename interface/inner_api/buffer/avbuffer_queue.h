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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_H

#include <functional>
#include <list>
#include <map>
#include <memory>
#include <string>
#include "buffer/avbuffer_queue_define.h"
#include "buffer/avbuffer_queue_producer.h"
#include "buffer/avbuffer_queue_consumer.h"
#include "surface.h"

namespace OHOS {
namespace Media {
// 当前调试版本，错误码统一用int32_t表示，0表示返回正确，非0表示返回错误。
class AVBufferQueue {
public:
    static std::shared_ptr<AVBufferQueue> Create(int32_t size, MemoryType type=MemoryType::UNKNOWN_MEMORY,
                                                 const std::string& name="");
    static std::shared_ptr<AVBufferQueue> Create(sptr<Surface>& surface, const std::string& name="");
    static std::shared_ptr<AVBufferQueue> CreateSurfaceWrapper(sptr<Surface>& surface, const std::string& name="");

    AVBufferQueue() = default;
    virtual ~AVBufferQueue() = default;
    AVBufferQueue(const AVBufferQueue&) = delete;

    virtual std::shared_ptr<AVBufferQueueProducer> GetProducer() = 0;
    virtual std::shared_ptr<AVBufferQueueConsumer> GetConsumer() = 0;

    // 获取跨进程智能指针对象
    virtual sptr<AVBufferQueueProducer> GetRemoteProducer() = 0;
    virtual sptr<AVBufferQueueConsumer> GetRemoteConsumer() = 0;

    virtual uint32_t GetQueueSize() const = 0;
    virtual Status SetQueueSize(uint32_t size) = 0;
};

} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_H
