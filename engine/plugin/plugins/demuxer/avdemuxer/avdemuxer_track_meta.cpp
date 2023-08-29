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

#include "avdemuxer_track_meta.h"
#define HST_LOG_TAG "AVDemuxerTrackMeta"
#include "foundation/log.h"
#include "foundation/utils/constants.h"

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
#define HST_LOG_TAG "AVDemuxerTrackMeta"
#include "avcodec_common.h"
#include "format.h"
#include "media_description.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace {
    using ConvertFunc = void (*)(const MediaAVCodec::Format &trackFormat, Meta &meta);

    struct FormatConvertor {
        std::string_view formatKey;
        ConvertFunc convertor;
    };

    FormatConvertor g_streamConvertors[] = {
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_TYPE,          ConvertTrackTypeToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME,          ConvertCodecMimeToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE,             ConvertBitrateToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_CONFIG,        ConvertCodecConfigToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH,               ConvertWidthToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT,              ConvertHeightToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_FRAME_RATE,          ConvertFrameRateToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE,         ConvertAudioSampleRateToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_AUDIO_SAMPLE_FORMAT, ConvertAudioSampleFormatToMetaInfo},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT,       ConvertChannelCountsToMetaInfo}
    };

    std::map<int32_t , MediaType> g_CodecMediaTypeMap = {
            {MediaAVCodec::MEDIA_TYPE_AUD, MediaType::AUDIO},
            {MediaAVCodec::MEDIA_TYPE_VID, MediaType::VIDEO},
            {MediaAVCodec::MEDIA_TYPE_SUBTITLE, MediaType::SUBTITLE},
    };

    std::map<std::string_view, MediaAVCodec::FormatDataType> g_MediaTrackKeyFormatTypeMap = {
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_TYPE, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, MediaAVCodec::FormatDataType::FORMAT_TYPE_STRING},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT64},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_CONFIG, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_FRAME_RATE, MediaAVCodec::FormatDataType::FORMAT_TYPE_DOUBLE},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_AUDIO_SAMPLE_FORMAT, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            {MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32},
            //{MediaAVCodec::MediaDescriptionKey::MD_KEY_AAC_IS_ADTS, MediaAVCodec::FormatDataType::FORMAT_TYPE_INT32}
    };*/

} // namespace
void ConvertTrackFormatToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    meta.Clear();
    for (auto &streamConvertor: g_streamConvertors) {
        if (trackFormat.ContainKey(streamConvertor.formatKey)) {
            streamConvertor.convertor(trackFormat, meta);
            return;
        }
    }
}

void ConvertTrackTypeToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t trackType;
    trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_TYPE, trackType);
    meta.Set<Tag::MEDIA_TYPE>(g_CodecMediaTypeMap[trackType]);
}

void ConvertCodecMimeToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    std::string mime;
    trackFormat.GetStringValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, mime);
    meta.Set<Tag::MIME>(mime);
}

void ConvertBitrateToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int64_t bitrate;
    trackFormat.GetLongValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, bitrate);
    meta.Set<Tag::MEDIA_BITRATE>(bitrate);
}

void ConvertCodecConfigToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    uint8_t *codecConfig;
    //TODO AVDemuxer is uint8_t, our type is std::vector<uint8_t>
    // trackFormat.GetBuffer(MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_CONFIG, codecConfig);
    //meta.Set<Tag::MEDIA_BITRATE>(codecConfig);
}

void ConvertWidthToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t width;
    trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, width);
    meta.Set<Tag::VIDEO_WIDTH>(width);
}

void ConvertHeightToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t height;
    trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, height);
    meta.Set<Tag::VIDEO_HEIGHT>(height);
}

void ConvertFrameRateToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    double frameRate;
    trackFormat.GetDoubleValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_FRAME_RATE, frameRate);
    meta.Set<Tag::VIDEO_FRAME_RATE>(frameRate);
}

void ConvertAudioSampleRateToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t audioSampleRate;
    trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, audioSampleRate);
    meta.Set<Tag::AUDIO_SAMPLE_RATE>(audioSampleRate);
}

void ConvertAudioSampleFormatToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t audioSampleFormat;
    // TODO AVDemuxer uint32_t,our type is class AudioSampleFormat
    //  trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, audioSampleFormat);
    //meta.Set<Tag::AUDIO_SAMPLE_FORMAT>(audioSampleFormat);
}

void ConvertChannelCountsToMetaInfo(const MediaAVCodec::Format &trackFormat, Meta &meta) {
    int32_t channels;
    trackFormat.GetIntValue(MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT, channels);
    meta.Set<Tag::AUDIO_CHANNELS>(channels);
}

} // namespace Plugin
} // namespace Media
} // namespace OHOS