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

#ifndef HISTREAMER_MEDIA_UTILS_H
#define HISTREAMER_MEDIA_UTILS_H

#include "plugin/common/plugin_audio_tags.h"
#include "plugin/common/plugin_video_tags.h"

namespace OHOS {
namespace Media {
uint8_t GetBytesPerSample(Plugin::AudioSampleFormat fmt);

uint32_t CalculateAudioBufferSize(uint32_t samplesPerFrame, uint32_t channels, Plugin::AudioSampleFormat sampleFormat);

uint32_t CalculateVideoBufferSize(uint32_t width, uint32_t height, Plugin::VideoPixelFormat pixelFormat);
} // namespace MEDIA
} // namespace OHOS
#endif //HISTREAMER_MEDIA_UTILS_H
