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

#include "audio_sampleformat.h"
#include <map>

namespace OHOS {
namespace Media {
const std::map<AudioSampleFormat, int32_t> SAMPLEFORMAT_INFOS = {
    {SAMPLE_U8, 8},
    {SAMPLE_S16LE, 16},
    {SAMPLE_S24LE, 24},
    {SAMPLE_S32LE, 32},
    {SAMPLE_F32LE, 32},
    {SAMPLE_U8P, 8},
    {SAMPLE_S16P, 16},
    {SAMPLE_S24P, 24},
    {SAMPLE_S32P, 32},
    {SAMPLE_F32P, 32},
    {SAMPLE_S8, 8},
    {SAMPLE_S8P, 8},
    {SAMPLE_U16, 16},
    {SAMPLE_U16P, 16},
    {SAMPLE_U24, 24},
    {SAMPLE_U24P, 24},
    {SAMPLE_U32, 32},
    {SAMPLE_U32P, 32},
    {SAMPLE_S64, 64},
    {SAMPLE_U64, 64},
    {SAMPLE_S64P, 64},
    {SAMPLE_U64P, 64},
    {SAMPLE_F64, 64},
    {SAMPLE_F64P, 64},
    {INVALID_WIDTH, -1},
};

int32_t AudioSampleFormatToBitDepth(AudioSampleFormat sampleFormat)
{
    if (SAMPLEFORMAT_INFOS.count(sampleFormat) != 0) {
        return SAMPLEFORMAT_INFOS.at(sampleFormat);
    }
    return -1;
}
} // namespace Media
} // namespace OHOS