/*
 * Copyright (C) 2021 Huawei Device Co., Ltd.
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

#include <memory>
#include "audio_capturer.h"
#include "audio_capture_creator.h"

namespace OHOS {
    namespace AudioStandard {
        AudioCapturer::~AudioCapturer() = default;

        std::unique_ptr<AudioCapturer> AudioCapturer::Create(AudioStreamType audioStreamType)
        {
            return AudioCaptureCreator::GetInstance().CreateAudioCapturer();
        }

        std::unique_ptr<AudioCapturer> AudioCapturer::Create(AudioStreamType audioStreamType, const AppInfo &appInfo)
        {
            (void)appInfo;
            return AudioCaptureCreator::GetInstance().CreateAudioCapturer();
        }

        std::vector<AudioSampleFormat> AudioCapturer::GetSupportedFormats()
        {
            return AUDIO_SUPPORTED_FORMATS;
        }

        std::vector<AudioChannel> AudioCapturer::GetSupportedChannels()
        {
            return CAPTURER_SUPPORTED_CHANNELS;
        }

        std::vector<AudioEncodingType> AudioCapturer::GetSupportedEncodingTypes()
        {
            return AUDIO_SUPPORTED_ENCODING_TYPES;
        }

        std::vector<AudioSamplingRate> AudioCapturer::GetSupportedSamplingRates()
        {
            return AUDIO_SUPPORTED_SAMPLING_RATES;
        }
    }  // namespace AudioStandard
}  // namespace OHOS
