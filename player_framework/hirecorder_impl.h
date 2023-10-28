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

#ifndef HI_RECORDER_IMPL_H
#define HI_RECORDER_IMPL_H

#include "i_recorder_engine.h"
#include "recorder_utils.h"
#include "recorder_param.h"
#include <cstdint>
#include <filter/filter.h>
#include <filter/filter_factory.h>
#include <inner_api/filter/muxer_filter.h>
#include <inner_api/filter/codec_filter.h>
#include <pipeline/pipeline.h>
#include <common/log.h>
#include <meta/mime_type.h>
#include <osal/task/mutex.h>
#include <osal/task/condition_variable.h>
#include <osal/task/autolock.h>

namespace OHOS {
namespace Media {
namespace Pipeline {
    enum class StateId {
        INIT,
        RECORDING_SETTING,
        READY,
        PAUSE,
        RECORDING,
        ERROR,
        BUTT,
    };

    class HiRecorderImpl {
    public:
        HiRecorderImpl(int32_t appUid, int32_t appPid, uint32_t appTokenId, uint64_t appFullTokenId);

        ~HiRecorderImpl();

        int32_t Init();

        int32_t SetVideoSource(VideoSourceType source, int32_t &sourceId);

        int32_t SetAudioSource(AudioSourceType source, int32_t &sourceId);

        int32_t SetOutputFormat(OutputFormatType format);

        int32_t SetObs(const std::weak_ptr<IRecorderEngineObs> &obs);

        int32_t Configure(int32_t sourceId, const RecorderParam &recParam);

        sptr<Surface> GetSurface(int32_t sourceId);

        int32_t Prepare();

        int32_t Start();

        int32_t Pause();

        int32_t Resume();

        int32_t Stop(bool isDrainAll);

        int32_t Reset();

        int32_t SetParameter(int32_t sourceId, const RecorderParam &recParam);

        void OnEvent(const Event &event);

        void OnCallback(std::shared_ptr<Filter> filter, const FilterCallBackCommand cmd,
                        StreamType outType);

    private:
        void ConfigureAudio(const RecorderParam &recParam);

        void ConfigureVideo(const RecorderParam &recParam);

        void ConfigureMuxer(const RecorderParam &recParam);

        bool CheckParamType(int32_t sourceId, const RecorderParam &recParam);

        void OnStateChanged(StateId state);

        std::atomic<uint32_t> audioCount_{0};
        std::atomic<uint32_t> videoCount_{0};
        std::atomic<uint32_t> audioSourceId_{0};
        std::atomic<uint32_t> videoSourceId_{0};
        int32_t appUid_{0};
        int32_t appPid_{0};
        uint32_t appTokenId_{0};
        uint64_t appFullTokenId_{0};

        std::shared_ptr<Pipeline> pipeline_;
        std::shared_ptr<AudioCaptureFilter> audioCaptureFilter_;
        std::shared_ptr<CodecFilter> audioEncoderFilter_;
        std::shared_ptr<CodecFilter> videoEncoderFilter_;
        std::shared_ptr<MuxerFilter> muxerFilter_;

        std::shared_ptr<EventReceiver> eventReceiver_;
        std::shared_ptr<FilterCallback> callback_;

        std::atomic<StateId> curState_;

        std::weak_ptr<IRecorderEngineObs> obs_{};
        OutputFormatType outputFormatType_{OutputFormatType::FORMAT_BUTT};
        int32_t fd_;
        int64_t maxDuration_;
        int64_t maxSize_;

        Mutex stateMutex_ {};
        ConditionVariable cond_ {};

    };
} //namespace Pipeline
} //namespace MEDIA
} //namespace OHOS
#endif // HI_RECORDER_IMPL_H