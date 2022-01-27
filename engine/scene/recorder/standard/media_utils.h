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

#ifndef HISTREAMER_MEDIA_UTILS_H
#define HISTREAMER_MEDIA_UTILS_H

#include "i_recorder_engine.h"
#include "foundation/error_code.h"
#include "plugin/common/plugin_source_tags.h"
#include "plugin/core/plugin_meta.h"
#include "utils/constants.h"

namespace OHOS {
namespace Media {
namespace Record {
/**
* @brief Max number of sources supported for multi-source concurrent recording.
*/
constexpr uint8_t VIDEO_SOURCE_MAX_COUNT = 1;
constexpr uint8_t AUDIO_SOURCE_MAX_COUNT = 1;

    /**
* @brief Invalid source id, represent that the source set fail result
*/
constexpr int32_t INVALID_SOURCE_ID = -1;

enum class RecorderSourceKind : int32_t {
    RECORDER_SOURCE_KIND_VIDEO,
    RECORDER_SOURCE_KIND_AUDIO,
    RECORDER_SOURCE_KIND_MAX,
};

struct RecorderSourceDesc {
    static const uint32_t RECORDER_SOURCE_KIND_MASK = 0xF00;
    static const uint32_t RECORDER_VIDEO_SOURCE_KIND_MASK = 0x100;
    static const uint32_t RECORDER_AUDIO_SOURCE_KIND_MASK = 0x200;
    static const uint32_t RECORDER_SOURCE_INDEX_MASK = 0xFF;
    /**
      Handle is currently represented as int32_t, and internal descripted as source kind mask + index :
      high 20bits(reserverd) + 4bits(source kind mask) + 8bits(index).
      The handle can uniquely identify the recorder source.
    */
    int32_t handle_ = DUMMY_SOURCE_ID;
    /* Auxiliary info */
    int32_t type_ = -1; // VideoSourceType or AudioSourceType etc. -1 represents invalid value for both source kind.

    void SetVideoSource(int32_t type, int32_t index)
    {
        type_ = type;
        handle_ = static_cast<int32_t>(RECORDER_VIDEO_SOURCE_KIND_MASK +
                                       (RECORDER_SOURCE_INDEX_MASK & static_cast<uint32_t>(index)));
    }

    void SetAudioSource(int32_t type, int32_t index)
    {
        type_ = type;
        handle_ = static_cast<int32_t>(RECORDER_AUDIO_SOURCE_KIND_MASK +
                                       (RECORDER_SOURCE_INDEX_MASK & static_cast<uint32_t>(index)));
    }

    bool IsAudio() const
    {
        return ((handle_ > 0) &&
                ((static_cast<uint32_t>(handle_) & RECORDER_SOURCE_KIND_MASK) == RECORDER_AUDIO_SOURCE_KIND_MASK));
    }

    bool IsVideo() const
    {
        return ((handle_ > 0) &&
                ((static_cast<uint32_t>(handle_) & RECORDER_SOURCE_KIND_MASK) == RECORDER_VIDEO_SOURCE_KIND_MASK));
    }
};

struct RecordParam {
    int32_t sourceId;
    uint32_t type;
    Plugin::Any any;
};

const std::map<OutputFormatType, std::string> g_outputFormatToMimeMap = {
    {OutputFormatType::FORMAT_DEFAULT, MEDIA_MIME_AUDIO_MPEG},
    {OutputFormatType::FORMAT_MPEG_4, MEDIA_MIME_AUDIO_MPEG},
    {OutputFormatType::FORMAT_M4A, MEDIA_MIME_CONTAINER_MP4},
};

#define CreateFileName(prefix, suffix) std::string{prefix}.append("_%Y%m%d%H%M%S").append(suffix)

const std::map<OutputFormatType, std::string> g_outputFormatToFormat = {
    {OutputFormatType::FORMAT_DEFAULT, CreateFileName("audio", ".m4a")},
    {OutputFormatType::FORMAT_MPEG_4, CreateFileName("video", ".mp4")},
    {OutputFormatType::FORMAT_M4A, CreateFileName("audio", ".m4a")},
};

int TransErrorCode(ErrorCode errorCode);
Plugin::SrcInputType TransAudioInputType(OHOS::Media::AudioSourceType sourceType);
Plugin::SrcInputType TransVideoInputType(OHOS::Media::VideoSourceType sourceType);
bool TransAudioEncoderFmt(OHOS::Media::AudioCodecFormat aFormat, Plugin::Meta& encoderMeta);
bool IsDirectory(const std::string& path);
bool ConvertDirPathToFilePath(const std::string& dirPath, OutputFormatType outputFormatType, std::string& filePath);
}  // namespace Record
}  // namespace Media
}  // namespace OHOS

#endif  // HISTREAMER_MEDIA_UTILS_H
