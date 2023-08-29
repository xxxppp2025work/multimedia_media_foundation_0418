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

#ifndef HISTREAMER_AVDEMUXER_TRACK_META_H
#define HISTREAMER_AVDEMUXER_TRACK_META_H

#include <memory>
#include <vector>
#include "plugin/common/plugin_tags.h"
#include "plugin/common/plugin_meta.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "libavformat/avformat.h"
#include "libavcodec/avcodec.h"
#ifdef __cplusplus
};
#endif

/* {MediaAVCodec::MediaDescriptionKey::MD_KEY_TRACK_TYPE, ConvertTrackTypeToMetaInfo},
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_MIME, ConvertCodecMimeToMetaInfo},
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE, ConvertBitrateToMetaInfo},
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_CODEC_CONFIG, ConvertCodecConfigToMetaInfo},
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_WIDTH, },
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_HEIGHT, },
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_FRAME_RATE, },
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE, },
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_AUDIO_SAMPLE_FORMAT, },
        {MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT, },*/

namespace OHOS::MediaAVCodec{
    class Format;
}

namespace OHOS {
namespace Media {
namespace Plugin {
void ConvertTrackFormatToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertTrackTypeToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertCodecMimeToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertBitrateToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertCodecConfigToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertWidthToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertHeightToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertFrameRateToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertAudioSampleRateToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertAudioSampleFormatToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);
void ConvertChannelCountsToMetaInfo(const MediaAVCodec::Format& trackFormat, Meta& meta);

} // namespace Plugin
} // namespace Media
} // namespace OHOS


#endif //HISTREAMER_AVDEMUXER_TRACK_META_H

