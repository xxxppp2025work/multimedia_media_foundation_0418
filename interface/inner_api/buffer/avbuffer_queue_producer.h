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

#include "avbuffer_queue_define.h"

namespace OHOS::Media {
    class AVBufferQueueProducer {
    public:
        AVBufferQueueProducer() = default;
        virtual ~AVBufferQueueProducer() = default;
        AVBufferQueueProducer(const AVBufferQueueProducer&) = delete;

        virtual int32_t RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                                      const AVBufferConfig& config, int32_t timeoutMs) = 0;
        virtual int32_t PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool cancel) = 0;
        virtual int32_t ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool cancel) = 0;

        virtual int32_t AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer) = 0;
        virtual int32_t DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) = 0;

        virtual int32_t SetBufferFilledListener(std::shared_ptr<IAVBufferFilledListener>& listener) = 0;
        virtual int32_t SetBufferAvailableListener(std::shared_ptr<IAVBufferAvailableListener>& listener) = 0;
    };
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_H
