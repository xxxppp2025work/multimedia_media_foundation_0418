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

#include <memory>
#include <functional>
#include <string>
#include "surface.h"
#include "av_buffer.h"

namespace OHOS::Media {
    using AVBufferConfig = struct {
        int bufferSize;
        MemoryType bufferType;
        // BufferRequestConfig在surface_type.h中定义
        BufferRequestConfig surfaceBufferConfig;
        int timeoutMs;
    };

    using AVBufferFilledListener = std::function<void(std::shared_ptr<AVBuffer>&, void*)>;
    using AVBufferAvailableListener = std::function<void(void*)>;

    // 当前调试版本，错误码统一用int32_t表示，0表示返回正确，非0表示返回错误。
    class AVBufferQueue {
    public:
        static std::shared_ptr<AVBufferQueue> Create(
                const std::string& name, int32_t size, MemoryType type=MemoryType::UNKNOWN);
        static std::shared_ptr<AVBufferQueue> Create(
                const std::string& name, sptr<Surface>& surface);
        static std::shared_ptr<AVBufferQueue> CreateSurfaceWrapper(
                const std::string& name, sptr<Surface>& surface);

        virtual ~AVBufferQueue() = default;
        AVBufferQueue(const AVBufferQueue&) = delete;
        AVBufferQueue operator=(const AVBufferQueue&) = delete;

        int32_t GetSize();
        int32_t SetSize(int32_t size);

        int32_t RequestBuffer(std::shared_ptr<AVBuffer>& buffer, const AVBufferConfig& config);
        int32_t CancelBuffer(std::shared_ptr<AVBuffer>& buffer);
        int32_t PushBuffer(std::shared_ptr<AVBuffer>& buffer, bool notifyToUser=false);

        int32_t AttachBuffer(std::shared_ptr<AVBuffer>& buffer);
        int32_t DetachBuffer(std::shared_ptr<AVBuffer>& buffer);

        int32_t AcquireBuffer(std::shared_ptr<AVBuffer>& buffer);
        int32_t ReleaseBuffer(std::shared_ptr<AVBuffer>& buffer);

        int32_t SetBufferFilledListener(std::shared_ptr<AVBufferFilledListener>& listener);
        int32_t SetProducerListener(std::shared_ptr<AVBufferAvailableListener>& listener);
        int32_t SetConsumerListener(std::shared_ptr<AVBufferAvailableListener>& listener);

    private:
        std::string name_;
        int32_t size_;
    };
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_H
