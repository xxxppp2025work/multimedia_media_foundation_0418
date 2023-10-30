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

#ifndef HISTREAMER_AUDIO_CAPTURE_PLUGIN_H
#define HISTREAMER_AUDIO_CAPTURE_PLUGIN_H

#include <string>
#include <memory>
#include "interface/inner_api/common/status.h"
#include "interface/inner_api/meta/meta.h"
#include "interface/inner_api/buffer/avbuffer.h"
#include "interface/inner_api/osal/task/mutex.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace AudioCapturePlugin {
using ValueType = Any;

class AudioCapturePlugin {
public:
    explicit AudioCapturePlugin(std::string name);
    ~AudioCapturePlugin();

    Status Init();

    Status Deinit();

    Status Prepare();

    Status Reset();

    Status Start();

    Status Stop();

    Status GetParameter(std::shared_ptr<Meta>& meta);

    Status SetParameter(const std::shared_ptr<Meta>& meta);

    Status Read(std::shared_ptr<AVBuffer>& buffer, size_t expectedLen);

    Status GetSize(uint64_t& size);

private:
    Status DoDeinit();

    bool AssignSampleRateIfSupported(const ValueType& value);
    bool AssignChannelNumIfSupported(const ValueType& value);
    bool AssignSampleFmtIfSupported(const ValueType& value);

    Status SetParameterByTag(TagType tag, const ValueType& value);

    Status GetAudioTimeLocked(int64_t& audioTimeNs);

    Mutex captureMutex_ {};
    std::unique_ptr<AudioCapturer> audioCapturer_ {nullptr};
    AudioCapturerParams capturerParams_ {};
    int64_t bitRate_ {0};
    uint32_t appTokenId_ {0};
    int32_t appUid_ {0};
    int32_t appPid_ {0};
    size_t bufferSize_ {0};
};
} // namespace AuCapturePlugin
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_AUDIO_CAPTURE_PLUGIN_H

