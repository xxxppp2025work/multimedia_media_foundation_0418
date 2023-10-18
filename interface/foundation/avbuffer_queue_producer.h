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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H

#include "avbuffer_queue.h"
// #include "iavbuffer_queue_producer.h"

namespace OHOS::Media {
    class AVBufferQueueProducer/* : IRemoteStub<IAVBufferQueueProducer> */ {
    public:
        AVBufferQueueProducer(std::shared_ptr<AVBufferQueue>& bufferQueue);
        virtual ~AVBufferQueueProducer() = default;
        AVBufferQueueProducer(const AVBufferQueueProducer&) = delete;
        AVBufferQueueProducer operator=(const AVBufferQueueProducer&) = delete;

        // IPC服务端接口
//        virtual OnRemoteRequest(uint32_t code, MessageParcel& arguments,
//                MessageParcel& reply, MessageOption& option) override;

        int32_t RequestBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
        int32_t CancelBuffer(std::shared_ptr<AVBuffer>& buffer);
        int32_t PushBuffer(std::shared_ptr<AVBuffer>& buffer, bool notifyToUser=false);

        int32_t AttachBuffer(std::shared_ptr<AVBuffer>& buffer);
        int32_t DetachBuffer(std::shared_ptr<AVBuffer>& buffer);

        int32_t SetBufferAvailableListener(std::shared_ptr<AVBufferAvailableListener>& listener);

    private:
        std::shared_ptr<AVBufferQueue> bufferQueue_;
    };
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H
