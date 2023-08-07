/*
 * Copyright (C) 2022 Huawei Device Co., Ltd.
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
#include "audio_capture_creator.h"
#include <fstream>
#include <iostream>
#include "audio_capturer_impl.h"
namespace OHOS {
    namespace AudioStandard {
        AudioCaptureCreator& AudioCaptureCreator::GetInstance()
        {
            static AudioCaptureCreator impl;
            return  impl;
        }

        void AudioCaptureCreator::SetPcmPath(std::string pcmPath)
        {
            std::ofstream  file;
            file.open(saveFilename_, std::ios::out);
            for (auto str : pcmPath) {
                file << str;
            }
            file.flush();
            file.close();
        }

        std::unique_ptr<AudioCapturer> AudioCaptureCreator::CreateAudioCapturer()
        {
            std::ifstream file;
            char readChar;
            std::string pcmPath;
            file.open(saveFilename_, std::ios::in);
            if (file) {
                while ((readChar = file.get())) {
                    pcmPath += readChar;
                }
            }
            file.close();
            return std::make_unique<AudioCapturerImpl>(pcmPath);
        }
    }
}
