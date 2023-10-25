/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#ifndef HISTREAMER_AUDIO_SINK_H
#define HISTREAMER_AUDIO_SINK_H
#include "inner_api/common/status.h"
#include "inner_api/meta/meta.h"
#include "inner_api/buffer/avbuffer_queue.h"

namespace OHOS {
namespace Media {
class AudioSink {
public:
    explicit AudioSink();
    ~AudioSink();
    Status Init(std::shared_ptr<Meta>& meta);
    std::shared_ptr<AVBufferQueue> GetInputBufferQueue();
    Status SetParameter(std::shared_ptr<Meta>& meta);
    Status GetParameter(std::shared_ptr<Meta>& meta);
    Status Prepare();
    Status Start();
    Status Stop();

    Status Pause();
    Status Release();

    Status SetVolume(float volume);
protected:
    //std::atomic<FilterState> state_;
private:
    //std::shared_ptr<Plugin::AudioSinkPlugin> plugin_ {};
    std::shared_ptr<AVBufferQueueProducer> inputBufferQueueProducer_;
    std::shared_ptr<AVBufferQueueConsumer> inputBufferQueueConsumer_;
};

}
}

#endif //HISTREAMER_AUDIO_SINK_H
