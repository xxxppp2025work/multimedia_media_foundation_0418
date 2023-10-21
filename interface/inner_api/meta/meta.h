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

#ifndef HISTREAMER_PLUGIN_TAG_VALUE_MAP_H
#define HISTREAMER_PLUGIN_TAG_VALUE_MAP_H

#include "plugin/common/plugin_audio_tags.h"
#include "plugin/common/plugin_source_tags.h"
#include "plugin/common/plugin_tags.h"
#include "plugin/common/plugin_types.h"
#include "plugin/common/plugin_video_tags.h"
#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)
#include "plugin/common/surface_allocator.h"
#endif

namespace OHOS {
namespace Media {
namespace Plugin {
#define DEFINE_INSERT_GET_FUNC(condition, ValueType)             \
        template<Tag tag>                                        \
        inline typename std::enable_if<(condition), bool>::type  \
        Set(ValueType value)                                     \
        {                                                        \
            auto iter = map_.find(tag);                          \
            if (iter != map_.end()) {                            \
                map_.erase(iter++);                              \
            }                                                    \
            map_.insert(std::make_pair(tag, value));             \
            return true;                                         \
        }                                                        \
        template<Tag tag>                                        \
        inline typename std::enable_if<(condition), bool>::type  \
        Get(ValueType& value) const                              \
        {                                                        \
            if (map_.count(tag) == 0) {                          \
                return false;                                    \
            }                                                    \
            return AnyCast<ValueType>(&map_.at(tag), value);     \
        }


using MapIt = std::map<Tag, Any>::const_iterator;
class Meta {
public:
#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)
    DEFINE_INSERT_GET_FUNC(tag == Key::BUFFER_ALLOCATOR or tag == Key::VIDEO_SURFACE,
                           std::shared_ptr<SurfaceAllocator>);
#endif
    DEFINE_INSERT_GET_FUNC(tag == Key::SRC_INPUT_TYPE, SrcInputType);
    DEFINE_INSERT_GET_FUNC(tag == Key::MEDIA_CODEC_CONFIG, std::vector<uint8_t>);
    DEFINE_INSERT_GET_FUNC(
        tag == Key::AUDIO_CHANNEL_LAYOUT or
        tag == Key::AUDIO_OUTPUT_CHANNEL_LAYOUT, AudioChannelLayout);
    DEFINE_INSERT_GET_FUNC(tag == Key::AUDIO_SAMPLE_FORMAT, AudioSampleFormat);
    DEFINE_INSERT_GET_FUNC(tag == Key::AUDIO_AAC_PROFILE, AudioAacProfile);
    DEFINE_INSERT_GET_FUNC(tag == Key::AUDIO_AAC_STREAM_FORMAT, AudioAacStreamFormat);
    DEFINE_INSERT_GET_FUNC(tag == Key::VIDEO_PIXEL_FORMAT, VideoPixelFormat);
    DEFINE_INSERT_GET_FUNC(tag == Key::MEDIA_SEEKABLE, Seekable);
    DEFINE_INSERT_GET_FUNC(tag == Key::MEDIA_TYPE, MediaType);
    DEFINE_INSERT_GET_FUNC(tag == Key::VIDEO_BIT_STREAM_FORMAT, std::vector<VideoBitStreamFormat>);
    DEFINE_INSERT_GET_FUNC(tag == Key::VIDEO_H264_PROFILE, VideoH264Profile);
    DEFINE_INSERT_GET_FUNC(
        tag == Key::TRACK_ID or
        tag == Key::REQUIRED_OUT_BUFFER_CNT or
        tag == Key::BUFFERING_SIZE or
        tag == Key::WATERLINE_HIGH or
        tag == Key::WATERLINE_LOW or
//        tag == Key::AUDIO_CHANNELS or
        tag == Key::AUDIO_SAMPLE_RATE or
        tag == Key::AUDIO_SAMPLE_PER_FRAME or
        tag == Key::AUDIO_OUTPUT_CHANNELS or
        tag == Key::AUDIO_MPEG_VERSION or
        tag == Key::AUDIO_MPEG_LAYER or
        tag == Key::AUDIO_AAC_LEVEL or
//        tag == Key::VIDEO_WIDTH or
        tag == Key::VIDEO_HEIGHT or
        tag == Key::VIDEO_FRAME_RATE or
        tag == Key::VIDEO_MAX_SURFACE_NUM or
        tag == Key::VIDEO_H264_LEVEL or
        tag == Key::BITS_PER_CODED_SAMPLE, uint32_t);
//        tag == Key::USER_FRAME_NUMBER

    DEFINE_INSERT_GET_FUNC(
        tag == Key::MEDIA_DURATION or
        tag == Key::MEDIA_BITRATE or
        tag == Key::MEDIA_START_TIME or
        tag == Key::USER_FRAME_PTS or
        tag == Key::USER_PUSH_DATA_TIME, int64_t);

    DEFINE_INSERT_GET_FUNC(
        tag == Key::MEDIA_FILE_SIZE or
        tag == Key::MEDIA_POSITION, uint64_t);
    DEFINE_INSERT_GET_FUNC(
        tag == Key::VIDEO_CAPTURE_RATE, double);
    DEFINE_INSERT_GET_FUNC(
//        tag == Key::MIME or
        tag == Key::MEDIA_FILE_URI or
//        tag == Key::MEDIA_TITLE or
        tag == Key::MEDIA_ARTIST or
        tag == Key::MEDIA_LYRICIST or
        tag == Key::MEDIA_ALBUM or
        tag == Key::MEDIA_ALBUM_ARTIST or
        tag == Key::MEDIA_DATE or
        tag == Key::MEDIA_COMMENT or
        tag == Key::MEDIA_GENRE or
        tag == Key::MEDIA_COPYRIGHT or
        tag == Key::MEDIA_LANGUAGE or
        tag == Key::MEDIA_DESCRIPTION or
        tag == Key::USER_TIME_SYNC_RESULT or
        tag == Key::USER_AV_SYNC_GROUP_INFO or
        tag == Key::USER_SHARED_MEMORY_FD or
        tag == Key::MEDIA_LYRICS, std::string);
    Meta& operator=(const Meta& other)
    {
        map_ = other.map_;
        return *this;
    }

    Meta() {
    };

    Meta(const Meta& other)
    {
        map_ = other.map_;
    }

    ValueType& operator[](const Tag &tag)
    {
        return map_[tag];
    }

    MapIt begin() const // to support for (auto e : Meta), must use begin/end name
    {
        return map_.cbegin();
    }

    MapIt end() const
    {
        return map_.cend();
    }

    void Clear()
    {
        map_.clear();
    }

    MapIt Find(Tag tag) const
    {
        return map_.find(tag);
    }

    bool Empty() const
    {
        return map_.empty();
    }

    template <typename T>
    void SetData(Plugin::Tag id, const T& value)
    {
        map_[id] = value;
    }

    template <typename T>
    bool GetData(Plugin::Tag id, T& value) const
    {
        auto ite = map_.find(id);
        if (ite == map_.end() || !ite->second.SameTypeWith(typeid(T))) {
            return false;
        }
        value = Plugin::AnyCast<T>(ite->second);
        return true;
    }

    bool GetData(Plugin::Tag id, Plugin::ValueType& value) const
    {
        auto ite = map_.find(id);
        if (ite == map_.end()) {
            return false;
        }
        value = ite->second;
        return true;
    }

    void Remove(Plugin::Tag id)
    {
        auto ite = map_.find(id);
        if (ite != map_.end()) {
            map_.erase(ite);
        }
    }

    void GetKeys(std::vector<Tag>& keys) const
    {
        int cnt = 0;
        keys.resize(map_.size());
        for (const auto& tmp : map_) {
            keys[cnt++] = tmp.first;
        }
    }
private:
    std::map<Tag, Any> map_;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_TAG_VALUE_MAP_H
