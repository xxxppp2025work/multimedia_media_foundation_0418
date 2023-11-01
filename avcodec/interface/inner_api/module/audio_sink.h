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
#include "inner_api/buffer/avbuffer_queue_define.h"
#include "plugin/audio_sink_plugin.h"
#include "inner_api/filter/filter.h"
#include "interface/inner_api/common/log.h"
#include "interface/inner_api/plugin/plugin_manager.h"

namespace OHOS {
namespace Media {
class AudioSink : public std::enable_shared_from_this<AudioSink> {
public:
    explicit AudioSink();
    ~AudioSink();
    Status Init(std::shared_ptr<Meta>& meta);
    std::shared_ptr<AVBufferQueueProducer> GetInputBufferQueue();
    Status SetParameter(std::shared_ptr<Meta>& meta);
    Status GetParameter(std::shared_ptr<Meta>& meta);
    Status Prepare();
    Status Start();
    Status Stop();

    Status Pause();
    Status SetVolume(float volume);
    void ProcessOutputBuffer(sptr<AVBufferQueueConsumer> outBuffer);

    class AVBufferAvailableListener : public IConsumerListener {
    public:
        AVBufferAvailableListener(std::shared_ptr<AudioSink> audioSink) {
            audioSink_ = audioSink;
        }

        void OnBufferAvailable(sptr<AVBufferQueueConsumer> outBuffer) override {
            audioSink_->ProcessOutputBuffer(outBuffer);
        }
    private:
        std::shared_ptr<AudioSink> audioSink_;
    };
protected:
    std::atomic<OHOS::Media::Pipeline::FilterState> state_;
private:
    Status PrepareInputBufferQueue();
    std::shared_ptr<Plugin::AudioSinkPlugin> CreatePlugin(std::shared_ptr<Meta> meta);
    std::shared_ptr<Plugin::AudioSinkPlugin> plugin_ {};
    std::shared_ptr<AVBufferQueue> inputBufferQueue_;
    std::shared_ptr<AVBufferQueueProducer> inputBufferQueueProducer_;
    std::shared_ptr<AVBufferQueueConsumer> inputBufferQueueConsumer_;
};

}
}

#endif //HISTREAMER_AUDIO_SINK_H
