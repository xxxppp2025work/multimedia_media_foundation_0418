/*
 * Copyright (C) 2023-2023 Huawei Device Co., Ltd.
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

#include "media_foundation_napi.h"
#include <map>
#include <vector>
#include <string_view>
#include "foundation/log.h"
#include "mediafoundation_errors.h"

namespace OHOS {
namespace MediaFoundation {
struct JsFoundationEnumInt {
    std::string_view foundationEnumName;
    int32_t foundationEnumInt;
};

struct JsFoundationString {
    std::string_view foundationEnumName;
    std::string_view foundationEnumString;
};

static const std::vector<struct JsFoundationEnumInt> g_mediaErrorCode = {
    { "MSERR_OK", MediaErrorCode::MSERR_EXT_OK },
    { "MSERR_NO_MEMORY", MediaErrorCode::MSERR_EXT_NO_MEMORY },
    { "MSERR_OPERATION_NOT_PERMIT", MediaErrorCode::MSERR_EXT_OPERATE_NOT_PERMIT },
    { "MSERR_INVALID_VAL", MediaErrorCode::MSERR_EXT_INVALID_VAL },
    { "MSERR_IO", MediaErrorCode::MSERR_EXT_IO },
    { "MSERR_TIMEOUT", MediaErrorCode::MSERR_EXT_TIMEOUT },
    { "MSERR_UNKNOWN", MediaErrorCode::MSERR_EXT_UNKNOWN },
    { "MSERR_SERVICE_DIED", MediaErrorCode::MSERR_EXT_SERVICE_DIED },
    { "MSERR_INVALID_STATE", MediaErrorCode::MSERR_EXT_INVALID_STATE },
    { "MSERR_UNSUPPORTED", MediaErrorCode::MSERR_EXT_UNSUPPORT },
};

static const std::vector<struct JsFoundationEnumInt> g_AVErrorCode = {
    { "AVERR_OK", AVErrorCode::MSERR_EXT_API9_OK },
    { "AVERR_NO_PERMISSION", AVErrorCode::MSERR_EXT_API9_NO_PERMISSION },
    { "AVERR_INVALID_PARAMETER", AVErrorCode::MSERR_EXT_API9_INVALID_PARAMETER },
    { "AVERR_UNSUPPORT_CAPABILITY", AVErrorCode::MSERR_EXT_API9_UNSUPPORT_CAPABILITY },
    { "AVERR_NO_MEMORY", AVErrorCode::MSERR_EXT_API9_NO_MEMORY },
    { "AVERR_OPERATE_NOT_PERMIT", AVErrorCode::MSERR_EXT_API9_OPERATE_NOT_PERMIT },
    { "AVERR_IO", AVErrorCode::MSERR_EXT_API9_IO },
    { "AVERR_TIMEOUT", AVErrorCode::MSERR_EXT_API9_TIMEOUT },
    { "AVERR_SERVICE_DIED", AVErrorCode::MSERR_EXT_API9_SERVICE_DIED },
    { "AVERR_UNSUPPORT_FORMAT", AVErrorCode::MSERR_EXT_API9_UNSUPPORT_FORMAT },
};

static const std::vector<struct JsFoundationEnumInt> g_bufferingInfoType = {
    { "BUFFERING_START", BufferingInfoType::BUFFERING_START },
    { "BUFFERING_END", BufferingInfoType::BUFFERING_END },
    { "BUFFERING_PERCENT", BufferingInfoType::BUFFERING_PERCENT },
    { "CACHED_DURATION", BufferingInfoType::CACHED_DURATION },
};

static const std::vector<struct JsFoundationEnumInt> g_mediaType = {
    { "MEDIA_TYPE_AUD", MediaType::MEDIA_TYPE_AUD },
    { "MEDIA_TYPE_VID", MediaType::MEDIA_TYPE_VID },
    { "MEDIA_TYPE_SUBTITLE", MediaType::MEDIA_TYPE_SUBTITLE },
};

static const std::vector<struct JsFoundationEnumInt> g_seekMode = {
    { "SEEK_NEXT_SYNC", SeekMode::SEEK_NEXT_SYNC },
    { "SEEK_PREV_SYNC", SeekMode::SEEK_PREVIOUS_SYNC },
    { "SEEK_CLOSEST_SYNC", SeekMode::SEEK_CLOSEST_SYNC },
    { "SEEK_CLOSEST", SeekMode::SEEK_CLOSEST },
};

static const std::vector<struct JsFoundationEnumInt> g_stateChangeReason = {
    { "USER", StateChangeReason::USER },
    { "BACKGROUND", StateChangeReason::BACKGROUND },
};

static const std::vector<struct JsFoundationString> g_containerFormatType = {
    { "CFT_MPEG_4", ContainerFormatType::CFT_MPEG_4 },
    { "CFT_MPEG_4A", ContainerFormatType::CFT_MPEG_4A },
};

static const std::vector<struct JsFoundationString> g_codecMimeType = {
    { "VIDEO_AVC", CodecMimeType::VIDEO_AVC },
    { "VIDEO_MPEG2", CodecMimeType::VIDEO_MPEG2 },
    { "VIDEO_HEVC", CodecMimeType::VIDEO_HEVC },
    { "VIDEO_VP8", CodecMimeType::VIDEO_VP8 },
    { "VIDEO_VP9", CodecMimeType::VIDEO_VP9 },
    { "VIDEO_MPEG4", CodecMimeType::VIDEO_MPEG4 },
    { "AUDIO_AMR_NB", CodecMimeType::AUDIO_AMR_NB },
    { "VIDEO_H263", CodecMimeType::VIDEO_H263 },
    { "AUDIO_AMR_WB", CodecMimeType::AUDIO_AMR_WB },
    { "AUDIO_MPEG", CodecMimeType::AUDIO_MPEG },
    { "AUDIO_AAC", CodecMimeType::AUDIO_AAC },
    { "AUDIO_OPUS", CodecMimeType::AUDIO_OPUS },
    { "AUDIO_RAW", CodecMimeType::AUDIO_RAW },
    { "AUDIO_FLAC", CodecMimeType::AUDIO_FLAC },
    { "AUDIO_VORBIS", CodecMimeType::AUDIO_VORBIS },
};

static const std::vector<struct JsFoundationString> g_mediaDescriptionKey = {
    { "MD_KEY_TRACK_TYPE", "track_type" },
    { "MD_KEY_TRACK_INDEX", "track_index" },
    { "MD_KEY_CODEC_MIME", "codec_mime" },
    { "MD_KEY_BITRATE", "bitrate" },
    { "MD_KEY_DURATION", "duration" },
    { "MD_KEY_MAX_INPUT_SIZE", "max_input_size" },
    { "MD_KEY_WIDTH", "width" },
    { "MD_KEY_MAX_ENCODER_FPS", "max_encoder_fps" },
    { "MD_KEY_HEIGHT", "height" },
    { "MD_KEY_AUDIO_SAMPLE_FORMAT", "audio_sample_format" },
    { "MD_KEY_PIXEL_FORMAT", "pixel_format" },
    { "MD_KEY_FRAME_RATE", "frame_rate" },
    { "MD_KEY_CAPTURE_RATE", "capture_rate" },
    { "MD_KEY_I_FRAME_INTERVAL", "i_frame_interval" },
    { "MD_KEY_REQUEST_I_FRAME", "req_i_frame" },
    { "MD_KEY_SUSPEND_INPUT_SURFACE", "suspend_input_surface" },
    { "MD_KEY_REPEAT_FRAME_AFTER", "repeat_frame_after" },
    { "MD_KEY_PROFILE", "codec_profile" },
    { "MD_KEY_QUALITY", "codec_quality" },
    { "MD_KEY_VIDEO_ENCODE_BITRATE_MODE", "video_encode_bitrate_mode" },
    { "MD_KEY_RECT_TOP", "rect_top" },
    { "MD_KEY_RECT_LEFT", "rect_left" },
    { "MD_KEY_RECT_BOTTOM", "rect_bottom" },
    { "MD_KEY_RECT_RIGHT", "rect_right" },
    { "MD_KEY_AUD_CHANNEL_COUNT", "channel_count" },
    { "MD_KEY_COLOR_STANDARD", "color_standard" },
    { "MD_KEY_AUD_SAMPLE_RATE", "sample_rate" },
    { "MD_KEY_LANGUAGE", "language" },
    { "MD_KEY_CUSTOM", "vendor.custom" },
};

static const std::map<std::string_view, const std::vector<struct JsFoundationEnumInt>&> g_intEnumClassMap = {
    { "AVErrorCode", g_AVErrorCode},
    { "MediaErrorCode", g_mediaErrorCode },
    { "BufferingInfoType", g_bufferingInfoType },
    { "MediaType", g_mediaType },
    { "SeekMode", g_seekMode },
    { "StateChangeReason", g_stateChangeReason},
};

static const std::map<std::string_view, const std::vector<struct JsFoundationString>&> g_stringEnumClassMap = {
    { "MediaDescriptionKey", g_mediaDescriptionKey },
    { "ContainerFormatType", g_containerFormatType },
    { "CodecMimeType", g_codecMimeType },
};

napi_value MediaFoundationNapi::JsFoundationEnumIntInit(napi_env env, napi_value exports)
{
    for (auto it = g_intEnumClassMap.begin(); it != g_intEnumClassMap.end(); it++) {
        auto &mediaEnumClassName = it->first;
        auto &enumItemVector = it->second;
        int32_t vecSize = enumItemVector.size();
        std::vector<napi_value> value;
        value.resize(vecSize);
        for (int32_t index = 0; index < vecSize; ++index) {
            napi_create_int32(env, enumItemVector[index].foundationEnumInt, &value[index]);
        }

        std::vector<napi_property_descriptor> property;
        property.resize(vecSize);
        for (int32_t index = 0; index < vecSize; ++index) {
            property[index] = napi_property_descriptor DECLARE_NAPI_STATIC_PROPERTY(
                enumItemVector[index].foundationEnumName.data(), value[index]);
        }

        auto napiConstructor = [](napi_env env, napi_callback_info info) {
            napi_value jsThis = nullptr;
            napi_get_cb_info(env, info, nullptr, nullptr, &jsThis, nullptr);
            return jsThis;
        };

        napi_value result = nullptr;
        napi_status napiStatus = napi_define_class(env, mediaEnumClassName.data(), NAPI_AUTO_LENGTH, napiConstructor,
            nullptr, property.size(), property.data(), &result);
        FALSE_RETURN_V_MSG_E(napiStatus == napi_ok, nullptr, "Failed to define mediaFoundation");

        napiStatus = napi_set_named_property(env, exports, mediaEnumClassName.data(), result);
        FALSE_RETURN_V_MSG_E(napiStatus == napi_ok, nullptr, "Failed to set result");
    }
    return exports;
}

napi_value MediaFoundationNapi::JsFoundationEnumStringInit(napi_env env, napi_value exports)
{
    for (auto it = g_stringEnumClassMap.begin(); it != g_stringEnumClassMap.end(); it++) {
        auto &enumType = it->first;
        auto &enumValue = it->second;
        int32_t vecSize = enumValue.size();
        std::vector<napi_value> value;
        value.resize(vecSize);
        for (int32_t index = 0; index < vecSize; ++index) {
            napi_create_string_utf8(env, enumValue[index].foundationEnumString.data(), NAPI_AUTO_LENGTH, &value[index]);
        }

        std::vector<napi_property_descriptor> property;
        property.resize(vecSize);
        for (int32_t index = 0; index < vecSize; ++index) {
            property[index] = napi_property_descriptor DECLARE_NAPI_STATIC_PROPERTY(
                enumValue[index].foundationEnumName.data(), value[index]);
        }

        auto constructor = [](napi_env env, napi_callback_info info) {
            napi_value jsThis = nullptr;
            napi_get_cb_info(env, info, nullptr, nullptr, &jsThis, nullptr);
            return jsThis;
        };

        napi_value result = nullptr;
        napi_status status = napi_define_class(env, enumType.data(), NAPI_AUTO_LENGTH, constructor,
            nullptr, property.size(), property.data(), &result);
        FALSE_RETURN_V_MSG_E(status == napi_ok, nullptr, "Failed to define mediaFoundation");

        status = napi_set_named_property(env, exports, enumType.data(), result);
        FALSE_RETURN_V_MSG_E(status == napi_ok, nullptr, "Failed to set result");
    }
    return exports;
}

napi_value MediaFoundationNapi::Init(napi_env env, napi_value exports)
{
    JsFoundationEnumIntInit(env, exports);
    JsFoundationEnumStringInit(env, exports);
    return exports;
}
} // namespace MediaFoundation
} // namespace OHOS