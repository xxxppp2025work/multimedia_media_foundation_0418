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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_DEFINE_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_DEFINE_H

#include "avbuffer.h"

#define LOG_D(fmt, ...)
#define LOG_I(fmt, ...)
#define LOG_W(fmt, ...)
#define LOG_E(fmt, ...)

namespace OHOS::Media {
#define AVBUFFER_QUEUE_MAX_QUEUE_SIZE 32
    using AVBuffer = MediaAVCodec::AVBuffer;
    using MemoryType = MediaAVCodec::MemoryType;
    using AVBufferConfig = MediaAVCodec::AVBufferConfig;
    using AVAllocatorFactory = MediaAVCodec::AVAllocatorFactory;

    class AVBufferQueue;

    class IAVBufferFilledListener {
    public:
        virtual void OnBufferFilled(std::shared_ptr<AVBuffer>&) = 0;
    };

    class IAVBufferAvailableListener {
    public:
        virtual void OnBufferAvailable(std::shared_ptr<AVBufferQueue>& outBuffer) = 0;
    };
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_DEFINE_H
