/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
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

#ifndef HISTREAMER_SCENE_RECORDER_STD_HST_REC_PARAM_H
#define HISTREAMER_SCENE_RECORDER_STD_HST_REC_PARAM_H
#include "recorder_param.h"
#include "plugin/common/plugin_tags.h"
namespace OHOS {
namespace Media {
namespace Record {

struct HstRecParam {
    int32_t srcId {-1};
    RecorderPublicParamType stdParamType {};
    Plugin::ValueType val;
    template<typename T>
    inline const T* GetValPtr() const
    {
        switch (stdParamType) {
            case VID_ENC_FMT: {
                if (!Plugin::SameTypeWith(val, VidEnc{VideoCodecFormat{}})) {
                    return nullptr;
                }
                break;
            }
            case VID_RECTANGLE: {
                if (!Plugin::SameTypeWith(val, VidRectangle{int32_t{}, int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case AUD_SAMPLERATE: {
                if (!Plugin::SameTypeWith(val, AudSampleRate{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case AUD_CHANNEL: {
                if (!Plugin::SameTypeWith(val, AudChannel{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case AUD_BITRATE: {
                if (!Plugin::SameTypeWith(val, AudBitRate{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case MAX_DURATION: {
                if (!Plugin::SameTypeWith(val, MaxDuration{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case MAX_SIZE:{
                if (!Plugin::SameTypeWith(val, MaxFileSize{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case VID_BITRATE:  {
                if (!Plugin::SameTypeWith(val, VidBitRate{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case VID_FRAMERATE: {
                if (!Plugin::SameTypeWith(val, VidFrameRate{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case VID_CAPTURERATE: {
                if (!Plugin::SameTypeWith(val, CaptureRate{double{}})) {
                    return nullptr;
                }
                break;
            }
            case VID_ORIENTATION_HINT: {
                if (!Plugin::SameTypeWith(val, RotationAngle{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case AUD_ENC_FMT: {
                if (!Plugin::SameTypeWith(val, AudEnc{AudioCodecFormat{}})) {
                    return nullptr;
                }
                break;
            }
            case OUT_FD: {
                if (!Plugin::SameTypeWith(val, OutFd{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case NEXT_OUT_FD: {
                if (!Plugin::SameTypeWith(val, NextOutFd{int32_t{}})) {
                    return nullptr;
                }
                break;
            }
            case GEO_LOCATION: {
                if (!Plugin::SameTypeWith(val, GeoLocation{float{}, float{}})) {
                    return nullptr;
                }
                break;
            }
            default:
                return nullptr;
        }
        return Plugin::AnyCast<T>(&val);
    }
};
} // Record
} // Media
} // OHOS
#endif // HISTREAMER_SCENE_RECORDER_STD_HST_REC_PARAM_H
