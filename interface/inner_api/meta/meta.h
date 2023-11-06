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

#ifndef MEDIA_FOUNDATION_META_H
#define MEDIA_FOUNDATION_META_H

#include <map>
#include "meta_key.h"
#include "audio_types.h"
#include "media_types.h"
#include "video_types.h"
#include "source_types.h"
#include "mime_type.h"
#include "any.h" // NOLINT
#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)
//#include "plugin/common/surface_allocator.h"
#endif

namespace OHOS {
namespace Media {

using namespace Plugin;
#define DECLARE_INFO_CLASS                                   \
    template<TagTypeCharSeq tagCharSeq, class Enable = void> \
    class ValueInfo {                                        \
        public:                                              \
            typedef uint32_t type;                           \
    };

#define DEFINE_INSERT_GET_FUNC(condition, Any, eValueType)   \
    template<TagTypeCharSeq tagCharSeq>                      \
    inline typename std::enable_if<(condition), bool>::type  \
    Set(Any value)                                           \
    {                                                        \
        TagType tag = tagCharSeq;                            \
        auto iter = map_.find(tag);                          \
        if (iter != map_.end()) {                            \
            map_.erase(iter++);                              \
        }                                                    \
        map_.insert(std::make_pair(tag, value));             \
        return true;                                         \
    }                                                        \
                                                             \
    template<TagTypeCharSeq tagCharSeq>                      \
    inline typename std::enable_if<(condition), bool>::type  \
    Get(Any& value) const                                    \
    {                                                        \
        TagType tag = tagCharSeq;                            \
        if (map_.count(tag) == 0) {                          \
            return false;                                    \
        }                                                    \
        return AnyCast<Any>(&map_.at(tag), value);           \
    }                                                        \
                                                             \
    template<TagTypeCharSeq tagCharSeq>                      \
    class ValueInfo<tagCharSeq, typename std::enable_if<condition>::type> \
    {                                                        \
        public:                                              \
            typedef Any type;                                \
    };                                                       \
    template<TagTypeCharSeq tagCharSeq>                      \
    inline typename std::enable_if<condition, ValueType>::type \
    GetValueType()                                           \
    {                                                        \
        return eValueType;                                   \
    }

using MapIt = std::map<TagType, Any>::const_iterator;
class Meta {
public:
#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)
//    DEFINE_INSERT_GET_FUNC(tagCharSeq == Tag::BUFFER_ALLOCATOR or tagCharSeq == Tag::VIDEO_SURFACE,
//                           std::shared_ptr<SurfaceAllocator>);
#endif
    enum struct ValueType : uint32_t {
        BOOL,
        UINT8_T,
        INT32_T,
        UINT32_T,
        INT64_T,
        UINT64_T,
        DOUBLE,
        VECTOR_UINT8,
        VECTOR_UINT32,
        STRING
    };

    DECLARE_INFO_CLASS

    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::SRC_INPUT_TYPE), Plugin::SrcInputType, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::MEDIA_CODEC_CONFIG) or
                           !strcmp(tagCharSeq, Tag::MEDIA_COVER),
                           std::vector<uint8_t>, ValueType::VECTOR_UINT8);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_CHANNEL_LAYOUT) or
                           !strcmp(tagCharSeq, Tag::AUDIO_OUTPUT_CHANNEL_LAYOUT),
                           Plugin::AudioChannelLayout, ValueType::UINT64_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_SAMPLE_FORMAT), Plugin::AudioSampleFormat,
                           ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_AAC_PROFILE), Plugin::AudioAacProfile, ValueType::UINT8_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_AAC_STREAM_FORMAT), Plugin::AudioAacStreamFormat,
                           ValueType::UINT8_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_PIXEL_FORMAT), Plugin::VideoPixelFormat,
                           ValueType::UINT32_T);
//    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::MEDIA_SEEKABLE), Plugin::Seekable);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::MEDIA_TYPE), Plugin::MediaType, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_BIT_STREAM_FORMAT), std::vector<Plugin::VideoBitStreamFormat>,
                           ValueType::VECTOR_UINT32);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_H264_PROFILE), Plugin::VideoH264Profile,
                           ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_ROTATION), Plugin::VideoRotation, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_COLOR_PRIMARIES), Plugin::ColorPrimary,
                           ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_COLOR_TRC), Plugin::TransferCharacteristic,
                           ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_COLOR_MATRIX_COEFF), Plugin::MatrixCoefficient,
                           ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_COLOR_RANGE), bool, ValueType::BOOL);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::MEDIA_CODEC_MIME), Plugin::MimeType, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_IS_HDR_VIVID), bool, ValueType::BOOL);

    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_AAC_IS_ADTS), uint32_t, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_MAX_INPUT_SIZE), uint32_t, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::AUDIO_MAX_OUTPUT_SIZE), uint32_t, ValueType::UINT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_H265_PROFILE), HEVCProfile, ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_H265_LEVEL), HEVCLevel, ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(!strcmp(tagCharSeq, Tag::VIDEO_CHROMA_LOCATION), ChromaLocation, ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(
        //!strcmp(tagCharSeq, Tag::TRACK_ID) or
        !strcmp(tagCharSeq, Tag::APP_UID) or
        !strcmp(tagCharSeq, Tag::APP_PID) or
        !strcmp(tagCharSeq, Tag::APP_TOKEN_ID) or
        !strcmp(tagCharSeq, Tag::REQUIRED_IN_BUFFER_CNT) or
        !strcmp(tagCharSeq, Tag::REQUIRED_IN_BUFFER_SIZE) or
        !strcmp(tagCharSeq, Tag::REQUIRED_OUT_BUFFER_CNT) or
        !strcmp(tagCharSeq, Tag::REQUIRED_OUT_BUFFER_SIZE) or
        !strcmp(tagCharSeq, Tag::BUFFERING_SIZE) or
        !strcmp(tagCharSeq, Tag::WATERLINE_HIGH) or
        !strcmp(tagCharSeq, Tag::WATERLINE_LOW) or
        !strcmp(tagCharSeq, Tag::AUDIO_CHANNEL_COUNT) or
        !strcmp(tagCharSeq, Tag::AUDIO_SAMPLE_RATE) or
        !strcmp(tagCharSeq, Tag::AUDIO_SAMPLE_PER_FRAME) or
        !strcmp(tagCharSeq, Tag::AUDIO_OUTPUT_CHANNELS) or
        !strcmp(tagCharSeq, Tag::AUDIO_MPEG_VERSION) or
        !strcmp(tagCharSeq, Tag::AUDIO_MPEG_LAYER) or
        !strcmp(tagCharSeq, Tag::AUDIO_AAC_LEVEL) or
        !strcmp(tagCharSeq, Tag::AUDIO_MAX_INPUT_SIZE) or
        !strcmp(tagCharSeq, Tag::AUDIO_MAX_OUTPUT_SIZE) or
        !strcmp(tagCharSeq, Tag::VIDEO_WIDTH) or
        !strcmp(tagCharSeq, Tag::VIDEO_HEIGHT) or
        !strcmp(tagCharSeq, Tag::VIDEO_FRAME_RATE) or
        !strcmp(tagCharSeq, Tag::VIDEO_DELAY) or
        !strcmp(tagCharSeq, Tag::VIDEO_MAX_SURFACE_NUM) or
        !strcmp(tagCharSeq, Tag::VIDEO_H264_LEVEL) or
        !strcmp(tagCharSeq, Tag::MEDIA_TRACK_COUNT) or
        !strcmp(tagCharSeq, Tag::MEDIA_HAS_VIDEO) or
        !strcmp(tagCharSeq, Tag::MEDIA_HAS_AUDIO) or
        !strcmp(tagCharSeq, Tag::AUDIO_AAC_IS_ADTS) or
        !strcmp(tagCharSeq, Tag::AUDIO_COMPRESSION_LEVEL) or
        !strcmp(tagCharSeq, Tag::BITS_PER_CODED_SAMPLE), uint32_t, ValueType::UINT32_T);
//        !strcmp(tagCharSeq, Tag::USER_FRAME_NUMBER
    DEFINE_INSERT_GET_FUNC(
                    !strcmp(tagCharSeq, Tag::MEDIA_TRACK_COUNT) or
                    !strcmp(tagCharSeq, Tag::MEDIA_HAS_VIDEO) or
                    !strcmp(tagCharSeq, Tag::MEDIA_HAS_AUDIO),
                    int32_t, ValueType::INT32_T);

    DEFINE_INSERT_GET_FUNC(
        !strcmp(tagCharSeq, Tag::APP_FULL_TOKEN_ID) or
        !strcmp(tagCharSeq, Tag::MEDIA_DURATION) or
        !strcmp(tagCharSeq, Tag::MEDIA_BITRATE) or
        !strcmp(tagCharSeq, Tag::MEDIA_START_TIME) or
        !strcmp(tagCharSeq, Tag::USER_FRAME_PTS) or
        !strcmp(tagCharSeq, Tag::USER_PUSH_DATA_TIME), int64_t, ValueType::INT64_T);

    DEFINE_INSERT_GET_FUNC(
        !strcmp(tagCharSeq, Tag::MEDIA_FILE_SIZE) or
        !strcmp(tagCharSeq, Tag::MEDIA_POSITION), uint64_t, ValueType::UINT64_T);
    DEFINE_INSERT_GET_FUNC(
        !strcmp(tagCharSeq, Tag::VIDEO_CAPTURE_RATE), double, ValueType::DOUBLE);
    DEFINE_INSERT_GET_FUNC(
            !strcmp(tagCharSeq, Tag::MEDIA_FILE_TYPE), FileType, ValueType::INT32_T);
    DEFINE_INSERT_GET_FUNC(
        !strcmp(tagCharSeq, Tag::MIME_TYPE) or
        !strcmp(tagCharSeq, Tag::MEDIA_FILE_URI) or
        !strcmp(tagCharSeq, Tag::MEDIA_TITLE) or
        !strcmp(tagCharSeq, Tag::MEDIA_ARTIST) or
        !strcmp(tagCharSeq, Tag::MEDIA_LYRICIST) or
        !strcmp(tagCharSeq, Tag::MEDIA_ALBUM) or
        !strcmp(tagCharSeq, Tag::MEDIA_ALBUM_ARTIST) or
        !strcmp(tagCharSeq, Tag::MEDIA_DATE) or
        !strcmp(tagCharSeq, Tag::MEDIA_COMMENT) or
        !strcmp(tagCharSeq, Tag::MEDIA_GENRE) or
        !strcmp(tagCharSeq, Tag::MEDIA_COPYRIGHT) or
        !strcmp(tagCharSeq, Tag::MEDIA_LANGUAGE) or
        !strcmp(tagCharSeq, Tag::MEDIA_DESCRIPTION) or
        !strcmp(tagCharSeq, Tag::USER_TIME_SYNC_RESULT) or
        !strcmp(tagCharSeq, Tag::USER_AV_SYNC_GROUP_INFO) or
        !strcmp(tagCharSeq, Tag::USER_SHARED_MEMORY_FD) or
        !strcmp(tagCharSeq, Tag::MEDIA_AUTHOR) or
        !strcmp(tagCharSeq, Tag::MEDIA_COMPOSER) or
        !strcmp(tagCharSeq, Tag::MEDIA_LYRICS), std::string, ValueType::STRING);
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

    Any& operator[](const TagType& tag)
    {
        return map_[tag];
    }

    Any& operator[](TagTypeCharSeq tag)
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

    MapIt Find(TagType tag) const
    {
        return map_.find(tag);
    }

    MapIt Find(TagTypeCharSeq tag) const
    {
        return map_.find(tag);
    }

    bool Empty() const
    {
        return map_.empty();
    }

    template <typename T>
    void SetData(const TagType& tag, const T& value)
    {
        map_[tag] = value;
    }

    template <typename T>
    void SetData(TagTypeCharSeq tag, const T& value)
    {
        map_[tag] = value;
    }

    template <typename T>
    bool GetData(const TagType& tag, T &value) const
    {
        auto ite = map_.find(tag);
        if (ite == map_.end() || !Any::IsSameTypeWith<T>(ite->second)) {
            return false;
        }
        value = AnyCast<T>(ite->second);
        return true;
    }

    template <typename T>
    bool GetData(TagTypeCharSeq tag, T &value) const
    {
        auto ite = map_.find(tag);
        if (ite == map_.end() || !Any::IsSameTypeWith<T>(ite->second)) {
            return false;
        }
        value = AnyCast<T>(ite->second);
        return true;
    }

    void Remove(const TagType& tag)
    {
        auto ite = map_.find(tag);
        if (ite != map_.end()) {
            map_.erase(ite);
        }
    }

    void Remove(TagTypeCharSeq tag)
    {
        auto ite = map_.find(tag);
        if (ite != map_.end()) {
            map_.erase(ite);
        }
    }

    void GetKeys(std::vector<TagType>& keys) const
    {
        int cnt = 0;
        keys.resize(map_.size());
        for (const auto& tmp : map_) {
            keys[cnt++] = tmp.first;
        }
    }
#ifdef MEDIA_OHOS
    // TODO: 最好把这两个函数移动到 meta.cpp 里面, 减少头文件对外暴露的内容，cpp中包含log.h，打印log也更方便
    bool ToParcel(MessageParcel &parcel) const
    {
        MessageParcel metaParcel;
        int32_t metaSize = 0;
        bool ret = true;
        for (auto it = begin(); it != end(); ++it) {
            ++metaSize;
            ret &= metaParcel.WriteString(it->first);
            ret &= it->second.ToParcel(metaParcel);
            if (!ret) {
                // MEDIA_LOG_E("fail to Marshalling Key: " PUBLIC_LOG_S, it->first.c_str());
                return false;
            }
            // MEDIA_LOG_D("success to Marshalling Key: " PUBLIC_LOG_S, it->first.c_str());
        }
        if (ret) {
            ret &= parcel.WriteUint32(metaSize);
            ret &= parcel.Append(metaParcel);
        }
        return ret;
    }
    bool FromParcel(MessageParcel &parcel)
    {
        map_.clear();
        uint32_t size = parcel.ReadUint32();
        for (uint32_t index = 0; index < size; index++) {
            std::string key = parcel.ReadString();
            std::string type = parcel.ReadString();
            Any value;
            if (value.FromParcel(parcel)) {
                map_[key] = value;
            } else {
                // MEDIA_LOG_E("fail to Unmarshalling Key: %{public}s", key.c_str());
                return false;
            }
            // MEDIA_LOG_D("success to Unmarshalling Key: %{public}s", key.c_str());
        }
        return true;
    }
#endif
private:
    std::map<TagType, Any> map_;
};
} // namespace Media
} // namespace OHOS
#endif // MEDIA_FOUNDATION_META_H
