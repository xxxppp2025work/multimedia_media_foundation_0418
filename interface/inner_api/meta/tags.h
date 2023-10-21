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

#ifndef HISTREAMER_PLUGIN_COMMON_TAGS_H
#define HISTREAMER_PLUGIN_COMMON_TAGS_H

#include <map> // NOLINT
#include <string>
#include <vector> // NOLINT
#include "plugin/common/any.h" // NOLINT

namespace OHOS {
namespace Media {
namespace Plugin {

enum struct AudioFormat : uint8_t {
    MPEG = 1,
    AAC,
};

enum struct VideoFormat : uint8_t {
    UNKNOWN = 0,
    H264 = 1,
    MPEG4 = 2,
};

enum class MediaType : uint32_t {
    UNKNOWN = 0,    ///< Usually treated as DATA
    AUDIO,
    VIDEO,
    SUBTITLE,
    ATTACHMENT,     ///< Opaque data information usually sparse
    DATA            ///< Opaque data information usually continuous
};

class Key {
public:
    /* -------------------- regular tag -------------------- */
    static constexpr const char REGULAR_TRACK_ID[] = "regular.trace.id";                           ///< track id
    static constexpr const char REQUIRED_OUT_BUFFER_CNT[] = "regular.required.out.buffer.cnt";     ///< required buffer count of plugin; read only tag
    static constexpr const char REQUIRED_OUT_BUFFER_SIZE[] = "regular.required.out.buffer.size";   ///< required buffer size of plugin; read only tag
    static constexpr const char BUFFER_ALLOCATOR[] = "regular.buffer.allocator";                   ///< Allocator, allocator to alloc buffers
    static constexpr const char BUFFERING_SIZE[] = "regular.buffering.size";                       ///< download buffer size
    static constexpr const char WATERLINE_HIGH[] = "regular.waterline.high";                       ///< high waterline
    static constexpr const char WATERLINE_LOW[] = "regular.waterline.low";                         ///< low waterline
    static constexpr const char SRC_INPUT_TYPE[] = "regular.src.input.type";                       ///< SrcInputType
    static constexpr const char BITS_PER_CODED_SAMPLE[] = "regular.bits.per.coded.sample";         ///< bits per coded sample
    static constexpr const char APP_TOKEN_ID[] = "regular.app.token.id";                           ///< app token id
    static constexpr const char APP_FULL_TOKEN_ID[] = "regular.app.full.token.id";                 ///< app full token id
    static constexpr const char APP_UID[] = "regular.app.uid";                                     ///< app uid
    static constexpr const char APP_PID[] = "regular.app.pid";                                     ///< app pid
    static constexpr const char AUDIO_RENDER_INFO[] = "regular.audio.render.info";                 ///< AudioRenderInfo, audio render info
    static constexpr const char AUDIO_INTERRUPT_MODE[] = "regular.audio.interrupt.mode";           ///< AudioInterruptMode, audio interrupt mode
    static constexpr const char VIDEO_SCALE_TYPE[] = "regular.video.scale.type";                   ///< VideoScaleType, video scale type
    static constexpr const char INPUT_MEMORY_TYPE[] = "regular.input.memory.type";                 ///< MemoryType
    static constexpr const char OUTPUT_MEMORY_TYPE[] = "regular.output.memory.type";               ///< MemoryType

    /* -------------------- media tag -------------------- */
    static constexpr const char MEDIA_ARTIST[] = "media.artist";                     ///< artist
    static constexpr const char MEDIA_LYRICIST[] = "media.lyricist";                 ///< lyricist
    static constexpr const char MEDIA_ALBUM[] = "media.album";                       ///< album
    static constexpr const char MEDIA_ALBUM_ARTIST[] = "media.album.artist";         ///< album artist
    static constexpr const char MEDIA_DATE[] = "media.date";                         ///< media date, format：YYYY-MM-DD
    static constexpr const char MEDIA_COMMENT[] = "media.comment";                   ///< comment
    static constexpr const char MEDIA_GENRE[] = "media.genre";                       ///< genre
    static constexpr const char MEDIA_COPYRIGHT[] = "media.copyright";               ///< copyright
    static constexpr const char MEDIA_LANGUAGE[] = "media.language";                 ///< language
    static constexpr const char MEDIA_DESCRIPTION[] = "media.description";           ///< description
    static constexpr const char MEDIA_LYRICS[] = "media.lyrics";                     ///< lyrics
    static constexpr const char MEDIA_DURATION[] = "media.duration";                 ///< duration based on {@link HST_TIME_BASE}
    static constexpr const char MEDIA_FILE_SIZE[] = "media.file.size";               ///< file size
    static constexpr const char MEDIA_BITRATE[] = "media.bitrate";                   ///< bite rate
    static constexpr const char MEDIA_FILE_URI[] = "media.file.uri";                 ///< file uri
    static constexpr const char MEDIA_CODEC_CONFIG[] = "media.codec.config";         ///< codec config. e.g. AudioSpecificConfig for mp4
    static constexpr const char MEDIA_POSITION[] = "media.position";                 ///< The byte position within media stream/file
    static constexpr const char MEDIA_START_TIME[] = "media.start.time";             ///< The start time of one track
    static constexpr const char MEDIA_SEEKABLE[] = "media.seekable";                 ///< enum Seekable: Seekable status of the media
    static constexpr const char MEDIA_PLAYBACK_SPEED[] = "media.playback.speed";     ///< double, playback speed
    static constexpr const char MEDIA_TYPE[] = "media.type";                         ///< enum MediaType: Audio Video Subtitle...

    /* -------------------- audio universal tag -------------------- */
    static constexpr const char AUDIO_CHANNEL_LAYOUT[] = "audio.channel.layout";                ///< @see AudioChannelLayout, stream channel layout
    static constexpr const char AUDIO_SAMPLE_RATE[] = "audio.sample.rate";                      ///< sample rate
    static constexpr const char AUDIO_SAMPLE_FORMAT[] = "audio.sample.format";                  ///< @see AudioSampleFormat
    static constexpr const char AUDIO_SAMPLE_PER_FRAME[] = "audio.sample.per.frame";            ///< sample per frame
    static constexpr const char AUDIO_OUTPUT_CHANNELS[] = "audio.output.channels";              ///< sink output channel num
    static constexpr const char AUDIO_OUTPUT_CHANNEL_LAYOUT[] = "audio.output.channel.layout";  ///< @see AudioChannelLayout, sink output channel layout

    /* -------------------- audio specific tag -------------------- */
    static constexpr const char AUDIO_MPEG_VERSION[] = "audio.mpeg.version";  ///< mpeg version
    static constexpr const char AUDIO_MPEG_LAYER[] = "audio.mpeg.layer";      ///< mpeg layer

    static constexpr const char AUDIO_AAC_PROFILE[] = "audio.aac.profile";               ///< @see AudioAacProfile
    static constexpr const char AUDIO_AAC_LEVEL[] = "audio.aac.level";                   ///< acc level
    static constexpr const char AUDIO_AAC_STREAM_FORMAT[] = "audio.aac.stream.format";   ///< @see AudioAacStreamFormat

    /* -------------------- video universal tag -------------------- */
    static constexpr const char VIDEO_HEIGHT[] = "video.height";                        ///< video height
    static constexpr const char VIDEO_PIXEL_FORMAT[] = "video.pixel.format";            ///< @see VideoPixelFormat
    static constexpr const char VIDEO_FRAME_RATE[] = "video.frame.rate";                ///< video frame rate
    static constexpr const char VIDEO_SURFACE[] = "video.surface";                      ///< @see class Surface
    static constexpr const char VIDEO_MAX_SURFACE_NUM[] = "video.max.surface_num";      ///< max video surface num
    static constexpr const char VIDEO_CAPTURE_RATE[] = "video.capture.rate";            ///< double, video capture rate
    static constexpr const char VIDEO_BIT_STREAM_FORMAT[] = "video.bit.stream.format";  ///< @see VideoBitStreamFormat

    /* -------------------- video specific tag -------------------- */
    static constexpr const char VIDEO_H264_PROFILE[] = "video.h264.profile";   ///< @see VideoH264Profile
    static constexpr const char VIDEO_H264_LEVEL[] = "video.h264.level";       ///< h264 level

    /* -------------------- user specific tag -------------------- */
    static constexpr const char USER_FRAME_PTS[] = "user.frame.pts";                     ///< The user frame pts
    static constexpr const char USER_TIME_SYNC_RESULT[] = "user.time.sync.result";       ///< std::string : The time sync result
    static constexpr const char USER_AV_SYNC_GROUP_INFO[] = "user.av.sync.group.info";   ///< std::string : The av sync group info
    static constexpr const char USER_SHARED_MEMORY_FD[] = "user.shared.memory.fd";       ///< std::string : The shared memory fd
    static constexpr const char USER_PUSH_DATA_TIME[] = "user.push.data.time";           ///< The user push data time
};
/**
 * @enum Media protocol type.
 *
 * @since 1.0
 * @version 1.0
 */
enum struct ProtocolType : uint32_t {
    UNKNOWN, ///< Unknown protocol
    FILE,    ///< File protocol, uri prefix: "file://"
    FD,      ///< File descriptor protocol, uri prefix: "fd://"
    STREAM,  ///< Stream protocol, uri prefix: "stream://"
    HTTP,    ///< Http protocol, uri prefix: "http://"
    HTTPS,   ///< Https protocol, uri prefix: "https://"
    HLS,     ///< Http live streaming protocol, uri prefix: "https://" or "https://" or "file://", suffix: ".m3u8"
    DASH,    ///< Dynamic adaptive streaming over Http protocol, uri prefix: "https://" or "https://", suffix: ".mpd"
    RTSP,    ///< Real time streaming protocol, uri prefix: "rtsp://"
    RTP,     ///< Real-time transport protocol, uri prefix: "rtp://"
    RTMP,    ///< RTMP protocol, uri prefix: "rtmp://"
    FTP,     ///< FTP protocol, uri prefix: "ftp://"
    UDP,     ///< User datagram protocol, uri prefix: "udp://"
};

using ValueType = Any;


/**
 * The tag content is stored in key-value format.
 */
using CodecConfig = std::vector<uint8_t>;

using Tag = const char*;
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_COMMON_TAGS_H
