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

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_CONSUMER_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_CONSUMER_H

#include "avbuffer.h"
#include "avbuffer_queue.h"

namespace OHOS::Media {
class AVBufferQueueConsumer {
public:
    AVBufferQueueConsumer(std::shared_ptr<AVBufferQueue>& bufferQueue);
    virtual ~AVBufferQueueConsumer() = default;
    AVBufferQueueConsumer(const AVBufferQueueConsumer&) = delete;
    AVBufferQueueConsumer operator=(const AVBufferQueueConsumer&) = delete;

    int32_t AcquireBuffer(std::shared_ptr<MediaAVCodec::AVBuffer>& buffer);
    int32_t ReleaseBuffer(std::shared_ptr<MediaAVCodec::AVBuffer>& buffer);

    int32_t AttachBuffer(std::shared_ptr<MediaAVCodec::AVBuffer>& buffer);
    int32_t DetachBuffer(std::shared_ptr<MediaAVCodec::AVBuffer>& buffer);

    int32_t SetBufferAvailableListener(std::shared_ptr<AVBufferAvailableListener>& listener);

private:
    std::shared_ptr<AVBufferQueue> bufferQueue_;
};
}

#endif // HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_CONSUMER_H
