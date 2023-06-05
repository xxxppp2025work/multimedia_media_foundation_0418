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

#include "foundation/utils/media_utils.h"
#include "foundation/log.h"
#include "plugin/common/plugin_attr_desc.h"
#include "plugin/common/plugin_buffer.h"

namespace OHOS {
namespace Media {
const uint32_t VIDEO_ALIGN_SIZE = 16;

uint8_t GetBytesPerSample(Plugin::AudioSampleFormat fmt)
{
    uint8_t bytesPerSample = 0;
    switch (fmt) {
        case Plugin::AudioSampleFormat::S64:
        case Plugin::AudioSampleFormat::S64P:
        case Plugin::AudioSampleFormat::U64:
        case Plugin::AudioSampleFormat::U64P:
        case Plugin::AudioSampleFormat::F64:
        case Plugin::AudioSampleFormat::F64P:
            bytesPerSample = 8; // 8 bytes
            break;
        case Plugin::AudioSampleFormat::F32:
        case Plugin::AudioSampleFormat::F32P:
        case Plugin::AudioSampleFormat::S32:
        case Plugin::AudioSampleFormat::S32P:
        case Plugin::AudioSampleFormat::U32:
        case Plugin::AudioSampleFormat::U32P:
            bytesPerSample = 4; // 4 bytes
            break;
        case Plugin::AudioSampleFormat::S24:
        case Plugin::AudioSampleFormat::S24P:
        case Plugin::AudioSampleFormat::U24:
        case Plugin::AudioSampleFormat::U24P:
            bytesPerSample = 3; // 3 bytes
            break;
        case Plugin::AudioSampleFormat::S16:
        case Plugin::AudioSampleFormat::S16P:
        case Plugin::AudioSampleFormat::U16:
        case Plugin::AudioSampleFormat::U16P:
            bytesPerSample = 2; // 2 bytes
            break;
        case Plugin::AudioSampleFormat::S8:
        case Plugin::AudioSampleFormat::S8P:
        case Plugin::AudioSampleFormat::U8:
        case Plugin::AudioSampleFormat::U8P:
            bytesPerSample = 1; // 1 bytes
            break;
        default:
            bytesPerSample = 0;
            break;
    }
    return bytesPerSample;
}

uint32_t CalculateAudioBufferSize(uint32_t samplesPerFrame, uint32_t channels, Plugin::AudioSampleFormat sampleFormat)
{
    return GetBytesPerSample(sampleFormat) * samplesPerFrame * channels;
}

uint32_t CalculateVideoBufferSize(uint32_t width, uint32_t height, Plugin::VideoPixelFormat pixelFormat)
{
    uint32_t bufferSize = 0;

    // YUV420: size = stride * height(Y+Y/4+Y/4) = stride * height * 1.5
    uint32_t stride = Plugin::AlignUp(width, VIDEO_ALIGN_SIZE);
    if (pixelFormat == Plugin::VideoPixelFormat::YUV420P ||
        pixelFormat == Plugin::VideoPixelFormat::NV21 ||
        pixelFormat == Plugin::VideoPixelFormat::NV12) {
        bufferSize = static_cast<uint32_t>(Plugin::AlignUp(stride, VIDEO_ALIGN_SIZE) *
                                           Plugin::AlignUp(height, VIDEO_ALIGN_SIZE) * 1.5); // 1.5: U&V=Y/4
        MEDIA_LOG_D("YUV output buffer size: " PUBLIC_LOG_U32, bufferSize);
    } else if (pixelFormat == Plugin::VideoPixelFormat::RGBA ||
               pixelFormat == Plugin::VideoPixelFormat::ARGB ||
               pixelFormat == Plugin::VideoPixelFormat::ABGR ||
               pixelFormat == Plugin::VideoPixelFormat::BGRA) {
        bufferSize = static_cast<uint32_t>(Plugin::AlignUp(stride, VIDEO_ALIGN_SIZE) *
                                           Plugin::AlignUp(height, VIDEO_ALIGN_SIZE) * 4); // 4: 32bit
        MEDIA_LOG_D("RGBA output buffer size: " PUBLIC_LOG_U32, bufferSize);
    } else {
        // need to check video sink support and calc buffer size
        MEDIA_LOG_E("Unsupported video pixel format: " PUBLIC_LOG_S, GetVideoPixelFormatNameStr(pixelFormat));
    }
    return bufferSize;
}
} // namespace MEDIA
} // namespace OHOS
