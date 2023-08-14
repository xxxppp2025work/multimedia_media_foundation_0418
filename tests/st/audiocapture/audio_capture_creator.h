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


#ifndef HISTREAMER_AUDIOCAPTURECREATOR_H
#define HISTREAMER_AUDIOCAPTURECREATOR_H
#include <string>
#include "audio_capturer.h"
namespace OHOS {
    namespace AudioStandard {
        class AudioCaptureCreator {
        public:
            static AudioCaptureCreator& GetInstance();
            void SetPcmPath(std::string pcmPath);
            std::unique_ptr<AudioCapturer> CreateAudioCapturer();

        private:
            AudioCaptureCreator(){};
            std::string saveFilename_ {"/data/test/media/pcmpath.txt"};

        };
    }
}

#endif //HISTREAMER_AUDIOCAPTURECREATOR_H
