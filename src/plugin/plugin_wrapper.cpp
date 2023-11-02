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

#include "plugin_wrapper.h"
#include <set>
#include "meta/meta_key.h"
#include "buffer/avbuffer.h"

namespace {
std::set<const char*> g_metaIdSet = {
    OHOS::Media::Tag::MIME_TYPE,
    OHOS::Media::Tag::REGULAR_TRACK_ID,
    OHOS::Media::Tag::MEDIA_CODEC_CONFIG,
    OHOS::Media::Tag::MEDIA_BITRATE,
    OHOS::Media::Tag::AUDIO_CHANNEL_COUNT,
    OHOS::Media::Tag::AUDIO_SAMPLE_RATE,
    OHOS::Media::Tag::AUDIO_SAMPLE_FORMAT,
    OHOS::Media::Tag::AUDIO_SAMPLE_PER_FRAME,
    OHOS::Media::Tag::AUDIO_CHANNEL_LAYOUT,
    OHOS::Media::Tag::MEDIA_TYPE,
    OHOS::Media::Tag::MEDIA_ARTIST,
    OHOS::Media::Tag::MEDIA_LYRICIST,
    OHOS::Media::Tag::MEDIA_ALBUM,
    OHOS::Media::Tag::MEDIA_ALBUM_ARTIST,
    OHOS::Media::Tag::MEDIA_DATE,
    OHOS::Media::Tag::MEDIA_COMMENT,
    OHOS::Media::Tag::MEDIA_GENRE,
    OHOS::Media::Tag::MEDIA_DESCRIPTION,
    OHOS::Media::Tag::MEDIA_COPYRIGHT,
    OHOS::Media::Tag::MEDIA_LANGUAGE,
    OHOS::Media::Tag::MEDIA_LYRICS,
    OHOS::Media::Tag::MEDIA_DURATION,
    OHOS::Media::Tag::MEDIA_FILE_URI,
    OHOS::Media::Tag::MEDIA_FILE_SIZE,
    OHOS::Media::Tag::MEDIA_SEEKABLE,
    OHOS::Media::Tag::MEDIA_TYPE,
    OHOS::Media::Tag::AUDIO_MPEG_VERSION,
    OHOS::Media::Tag::AUDIO_MPEG_LAYER,
    OHOS::Media::Tag::AUDIO_AAC_PROFILE,
    OHOS::Media::Tag::AUDIO_AAC_LEVEL,
    OHOS::Media::Tag::AUDIO_AAC_STREAM_FORMAT,
    OHOS::Media::Tag::VIDEO_WIDTH,
    OHOS::Media::Tag::VIDEO_HEIGHT,
    OHOS::Media::Tag::VIDEO_PIXEL_FORMAT,
    OHOS::Media::Tag::VIDEO_BIT_STREAM_FORMAT,
    OHOS::Media::Tag::VIDEO_FRAME_RATE,
    OHOS::Media::Tag::VIDEO_H264_LEVEL,
    OHOS::Media::Tag::VIDEO_H264_PROFILE,
    OHOS::Media::Tag::BITS_PER_CODED_SAMPLE,
};
}

namespace OHOS {
namespace Media {
namespace Plugin {
DataSourceWrapper::DataSourceWrapper(uint32_t pkgVersion, std::shared_ptr<DataSourceHelper> dataSource)
    : version(pkgVersion), helper(std::move(dataSource))
{
}

Status DataSourceWrapper::ReadAt(int64_t offset, std::shared_ptr<AVBuffer>& buffer, size_t expectedLen)
{
    return helper->ReadAt(offset, buffer, expectedLen);
}

Status DataSourceWrapper::GetSize(uint64_t& size)
{
    return helper->GetSize(size);
}

Seekable DataSourceWrapper::GetSeekable()
{
    return helper->GetSeekable();
}

void ConvertToMediaInfoHelper(uint32_t pkgVersion, const MediaInfo& src, MediaInfoHelper& dest)
{
    (void)(pkgVersion);
    for (auto const& global : src.general) {
        dest.globalMeta.SetData(global.first, global.second);
    }
    size_t streamSize = src.tracks.size();
    if (streamSize <= 0) {
        return;
    }
    dest.trackMeta.resize(streamSize);
    for (size_t i = 0; i < streamSize; ++i) {
        for (auto const& meta : src.tracks[i]) {
            if (g_metaIdSet.count(meta.first)) {
                dest.trackMeta[i].SetData(meta.first, meta.second);
            }
        }
    }
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS
