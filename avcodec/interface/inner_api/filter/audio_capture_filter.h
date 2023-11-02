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
#ifndef MEDIA_PIPELINE_AUDIO_CAPTURE_FILTER_H
#define MEDIA_PIPELINE_AUDIO_CAPTURE_FILTER_H

#ifdef RECORDER_SUPPORT

#include "inner_api/filter/filter.h"
#include "inner_api/common/status.h"
#include "inner_api/osal/task/task.h"
#include "avcodec/interface/plugin/audio_capture_plugin.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
#define HST_TIME_NONE ((int64_t)-1)

class AudioCaptureFilter : public Filter, public std::enable_shared_from_this<AudioCaptureFilter> {
public:
    explicit AudioCaptureFilter(std::string name, FilterType type);
    ~AudioCaptureFilter() override;

    void Init(const std::shared_ptr<EventReceiver>& receiver, const std::shared_ptr<FilterCallback>& callback) override;

    Status Prepare() override;
    
    Status Start() override;

    Status Pause() override;
    
    Status Resume() override;

    Status Stop() override;
    
    Status Flush() override;
    
    Status Release() override;

    void SetParameter(const std::shared_ptr<Meta>& meta) override;
    
    void GetParameter(std::shared_ptr<Meta>& meta) override;
    
    Status LinkNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType) override;
 
    Status UpdateNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType) override;

    Status UnLinkNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType) override;

    FilterType GetFilterType();

    Status SendEos();

    void OnLinkedResult(const std::shared_ptr<AVBufferQueueProducer>& queue, const std::shared_ptr<Meta>& meta) override;

protected:
    Status OnLinked(StreamType inType, const std::shared_ptr<Meta>& meta, const std::shared_ptr<FilterLinkCallback>& callback) override;

    Status OnUpdated(StreamType inType, const std::shared_ptr<Meta>& meta, const std::shared_ptr<FilterLinkCallback>& callback) override;

    Status OnUnLinked(StreamType inType, const std::shared_ptr<FilterLinkCallback>& callback) override;

    void SetOutputBufferQueue(const std::shared_ptr<AVBufferQueueProducer>& bufferQueue) override;

private:
    void ReadLoop();
    Status PrepareAudioCapture();
    std::shared_ptr<Task> taskPtr_ {nullptr};
    std::shared_ptr<Plugin::AudioCapturePlugin::AudioCapturePlugin> plugin_ {nullptr};
    std::shared_ptr<AVBufferQueueProducer> outputBufferQueue_;
    std::shared_ptr<EventReceiver> receiver_;
    
    std::shared_ptr<FilterCallback> callback_;
    std::shared_ptr<FilterLinkCallback> onLinkedResultCallback_;

    bool refreshTotalPauseTime_ {false};
    int64_t latestBufferTime_ {HST_TIME_NONE};
    int64_t latestPausedTime_ {HST_TIME_NONE};
    int64_t totalPausedTime_ {0};
    std::atomic<FilterState> state_ {FilterState::CREATED};
    std::atomic<bool> eos_ {false};
    Mutex pushDataMutex_ {};
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif
#endif // MEDIA_PIPELINE_AUDIO_CAPTURE_FILTER_H

