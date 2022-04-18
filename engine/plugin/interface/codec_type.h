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

/**
 * @addtogroup Codec
 * @{
 *
 * @brief Defines codec-related APIs
 *
 * including custom data types and functions for initializing audio and video codecs,
 * setting parameters, and controlling and transferring data.
 *
 * @since 1.0
 * @version 1.0
 */

/**
 * @file codec_type.h
 *
 * @brief Declares custom data types used in API declarations for the Codec module,
 * including the codec types, audio and video parameters, input and output data, and callbacks.
 *
 * @since 1.0
 * @version 1.0
 */

#ifndef CODEC_TYPE_H
#define CODEC_TYPE_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

/**
 * @brief Defines the pointer to the codec handle, which is the context information for function calls.
 */
typedef void *CODEC_HANDLETYPE;

/**
 * @brief Enumerates codec types.
 */
typedef enum {
    VIDEO_DECODER, /**< Video decoding */
    VIDEO_ENCODER, /**< Video encoding */
    AUDIO_DECODER, /**< Audio decoding */
    AUDIO_ENCODER, /**< Audio encoding */
    INVALID_TYPE   /**< Invalid type */
} CodecType;

/**
 * @brief Enumerates indexes of parameter types.
 */
typedef enum {
    KEY_MIMETYPE = 0x01,      /**< MIME type. For the value type, see {@link AvCodecMime}. */
    KEY_BUFFERSIZE,           /**< Buffer size. The value type is uint32_t. */
    KEY_LEFT_STREAM_FRAMES,   /**< Number of frames in the remaining data streams. The value type is uint32_t. */
    KEY_CODEC_TYPE,           /**< Codec type. For the value type, see {@link CodecType}. */

    KEY_BITRATE = 0x500,      /**< Bit rate. The value type is uint32_t. */
    KEY_WIDTH = 0x1000,       /**< Width. The value type is uint32_t. */
    KEY_HEIGHT,               /**< Hight. The value type is uint32_t. */
    KEY_STRIDE,               /**< Stride. The value type is uint32_t. */
    KEY_VIDEO_FIELD,          /**< Video field. For the value type, see {@link VideoField}. */
    KEY_PIXEL_FORMAT,         /**< Pixel format. For the value type, see {@link CodecPixelFormat}. */
    KEY_VIDEO_RC_MODE,        /**< Rate control mode. For the value type, see {@link VenCodeRcMode}. */
    KEY_VIDEO_GOP_MODE,       /**< GOP mode. For the value type, see {@link VenCodeGopMode}. */
    KEY_VIDEO_PIC_SIZE,       /**< Image resolution. For the value type, see {@link PicSize}. */
    KEY_VIDEO_PROFILE,        /**< Codec profile. The value type is uint32_t. */
    KEY_VIDEO_FRAME_RATE,     /**< Frame rate. The value type is uint32_t. */
    KEY_IMAGE_Q_FACTOR,       /**< Quality factor, range is [1, 99]. The value type is uint32_t */

    KEY_SAMPLE_RATE = 0x1500, /**< Sampling rate. The value type is uint32_t. */
    KEY_AUDIO_PROFILE,        /**< Audio encoding profile. The value type is uint32_t. */
    KEY_CHANNEL_COUNT,        /**< Number of channels. The value type is uint32_t. */
    KEY_SOUND_MODE,           /**< Audio channel mode. For the value type, see {@link AudioSoundMode}. */
    KEY_POINT_NUM_PER_FRAME,  /**< Number of sampling points per frame. The value type is uint32_t. */
    KEY_DEVICE_ID,            /**< Device ID. The value type is uint32_t. */
    KEY_AUDIO_SAMPLE_FORMAT,  /**< Audio sample format. For value type, see {@link AudioSampleFormat}. */
} ParamKey;

/**
 * @brief Enumerates control modes of the channel encoding rate.
 */
typedef enum {
    VENCOD_RC_CBR = 0, /**< Fixed bit rate*/
    VENCOD_RC_VBR,     /**< Variable bit rate */
    VENCOD_RC_AVBR,    /**< Adaptive variable bit rate */
    VENCOD_RC_QVBR,    /**< Quality-defined variable bit rate */
    VENCOD_RC_CVBR,    /**< Constrained variable bit rate */
    VENCOD_RC_QPMAP,   /**< Configuration-mapped quantization parameters */
    VENCOD_RC_FIXQP    /**< Fixed quantization parameters */
} VenCodeRcMode;

/**
 * @brief Enumerates types of group of pictures (GOP).
 */
typedef enum {
    VENCOD_GOPMODE_NORMALP = 0,   /**< P-frames using only one reference frame during encoding */
    VENCOD_GOPMODE_DUALP = 1,     /**< P-frames using two reference frames during encoding */
    VENCOD_GOPMODE_SMARTP = 2,    /**< Smart P-frames for encoding */
    VENCOD_GOPMODE_ADVSMARTP = 3, /**< Advanced smart P-frames for encoding */
    VENCOD_GOPMODE_BIPREDB = 4,   /**< B-frames for encoding */
    VENCOD_GOPMODE_LOWDELAYB = 5, /**< B-frames using only previous frames as references during encoding. */
    VENCOD_GOPMODE_INVALID,       /**< Invalid type */
} VenCodeGopMode;

/**
 * @brief Describes the dynamic parameter structure, which is mainly used
 * by {@link CodecCreate} and {@link CodecSetParameter}.
 */
typedef struct {
    ParamKey  key;  /**< Parameter type index */
    void      *val; /**< Pointer to the parameter value */
    int       size; /**< Parameter value size */
} Param;

/**
 * @brief Enumerates video frame fields.
 */
typedef enum {
    VID_FIELD_TOP         = 0x1,    /**< Top fields on even-number lines */
    VID_FIELD_BOTTOM      = 0x2,    /**< Bottom fields on odd-number lines */
    VID_FIELD_INTERLACED  = 0x3,    /**< Interlaced fields */
    VID_FIELD_FRAME       = 0x4,    /**< Non-interlaced frames */
    VID_FIELD_INVALID               /**< Invalid fields */
} VideoField;

/**
 * @brief Enumerates pixel formats.
 */
typedef enum {
    PIXEL_FORMAT_NONE,
    PIXEL_FORMAT_YUV_422_I,                /**< YUV422 interleaved format */
    PIXEL_FORMAT_YCBCR_422_SP,             /**< YCBCR422 semi-planar format */
    PIXEL_FORMAT_YCRCB_422_SP,             /**< YCRCB422 semi-planar format */
    PIXEL_FORMAT_YCBCR_420_SP,             /**< YCBCR420 semi-planar format */
    PIXEL_FORMAT_YCRCB_420_SP,             /**< YCRCB420 semi-planar format */
    PIXEL_FORMAT_YCBCR_422_P,              /**< YCBCR422 planar format */
    PIXEL_FORMAT_YCRCB_422_P,              /**< YCRCB422 planar format */
    PIXEL_FORMAT_YCBCR_420_P,              /**< YCBCR420 planar format */
    PIXEL_FORMAT_YCRCB_420_P,              /**< YCRCB420 planar format */
    PIXEL_FORMAT_YUYV_422_PKG,             /**< YUYV422 packed format */
    PIXEL_FORMAT_UYVY_422_PKG,             /**< UYVY422 packed format */
    PIXEL_FORMAT_YVYU_422_PKG,             /**< YVYU422 packed format */
    PIXEL_FORMAT_VYUY_422_PKG,             /**< VYUY422 packed format */
    PIXEL_FORMAT_VENDOR_MASK = 0x7F000000, /**< Reserved region for introducing vendor extensions */
    PIXEL_FORMAT_INVALID = 0x7FFFFFFF,     /**< Invalid pixel format */
} CodecPixelFormat;

/**
 * @brief Enumerates audio channel modes.
 */
typedef enum {
    AUD_SOUND_MODE_MONO   = 0, /**< Mono channel */
    AUD_SOUND_MODE_STEREO = 1, /**< Stereo mode*/
    AUD_SOUND_MODE_INVALID     /**< Invalid mode */
} AudioSoundMode;

/**
 * @brief Enumerates audio sampling rates.
 */
typedef enum {
    AUD_SAMPLE_RATE_8000   = 8000,    /**< 8 KHz */
    AUD_SAMPLE_RATE_12000  = 12000,   /**< 12 KHz */
    AUD_SAMPLE_RATE_11025  = 11025,   /**< 11.025 KHz */
    AUD_SAMPLE_RATE_16000  = 16000,   /**< 16 KHz */
    AUD_SAMPLE_RATE_22050  = 22050,   /**< 22.050 KHz */
    AUD_SAMPLE_RATE_24000  = 24000,   /**< 24 KHz */
    AUD_SAMPLE_RATE_32000  = 32000,   /**< 32 KHz  */
    AUD_SAMPLE_RATE_44100  = 44100,   /**< 44.1 KHz */
    AUD_SAMPLE_RATE_48000  = 48000,   /**< 48 KHz */
    AUD_SAMPLE_RATE_64000  = 64000,   /**< 64 KHz */
    AUD_SAMPLE_RATE_96000  = 96000,   /**< 96 KHz */
    AUD_SAMPLE_RATE_INVALID,          /**< Invalid sampling rate */
} AudioSampleRate;

/**
 * @brief Enumerates audio sample formats.
 * For planar sample formats, each audio channel is in a seperate data plane.
 * For packed sample formats, only the first data plane is used, and samples for each channel are interleaved.
 */
typedef enum {
    AUDIO_SAMPLE_FMT_U8,      /**< Unsigned 8 bits, packed */
    AUDIO_SAMPLE_FMT_S16,     /**< Signed 16 bits, packed */
    AUDIO_SAMPLE_FMT_S32,     /**< Signed 32 bits, packed */
    AUDIO_SAMPLE_FMT_FLOAT,   /**< Float, packed */
    AUDIO_SAMPLE_FMT_DOUBLE,  /**< Double, packed */
    AUDIO_SAMPLE_FMT_U8P,     /**< Unsigned 8 bits, planar */
    AUDIO_SAMPLE_FMT_S16P,    /**< Signed 16 bits, planar */
    AUDIO_SAMPLE_FMT_S32P,    /**< Signed 32 bits, planar */
    AUDIO_SAMPLE_FMT_FLOATP,  /**< Float, planar */
    AUDIO_SAMPLE_FMT_DOUBLEP, /**< Double, planar */
    AUDIO_SAMPLE_FMT_INVALID, /**< Invalid sampling format */
} AudioSampleFormat;

/**
* @brief Enumerates stream flags.
 */
typedef enum {
    STREAM_FLAG_KEYFRAME = 1,             /**< Keyframe */
    STREAM_FLAG_CODEC_SPECIFIC_INF = 2,   /**< Codec specifications */
    STREAM_FLAG_EOS = 4,                  /**< End of streams */
    STREAM_FLAG_PART_OF_FRAME = 8,        /**< Partial frame */
    STREAM_FLAG_END_OF_FRAME = 16,        /**< End of frames, used in pair with <b> STREAM_FLAG_PART_OF_FRAME</b> */
} StreamFlagType;

/**
* @brief Enumerates buffer types.
 */
typedef enum {
    BUFFER_TYPE_VIRTUAL = 0, /**< Data described by this buffer */
    BUFFER_TYPE_FD,          /**< Share mem file descriptor, which can be used cross processes */
    BUFFER_TYPE_HANDLE,      /**< Video frame buffer handle, For details, see {@link BufferHandle} */
} BufferType;

/**
 * @brief Describes buffer information.
 */
typedef struct {
    BufferType type;   /**< Buffer type */
    intptr_t buf;      /**< A reference to a data buffer, Used with buffer type */
    uint32_t offset;   /**< Buffer offset */
    uint32_t length;   /**< Length of valid data */
    uint32_t capacity; /**< Total size of buffer blocks*/
} CodecBufferInfo;

/**
 * @brief Describes input information.
 */
//typedef struct {
//    int64_t    timeStamp;      /**< Input timestamp */
//    uint32_t   flag;           /**< Input flag. For details, see {@link StreamFlagType}. */
//    uint32_t   bufferCnt;      /**< Number of buffers */
//    CodecBufferInfo buffer[0]; /**< Pointer to the buffer description. For details, see {@link CodecBufferInfo}. */
//} CodecIoInfo;

/**
 * @brief Describes input information.
 */
typedef struct {
    uint32_t   bufferCnt;     /**< Number of buffers */
    CodecBufferInfo *buffers; /**< Pointer to the buffer description. For details, see {@link CodecBufferInfo}. */
    int64_t  timeStamp;       /**< Input timestamp */
    uint32_t  flag;           /**< Input flag. For details, see {@link StreamFlagType}. */
} CodecInputInfo;

/**
 * @brief Describes output information.
 */
typedef struct {
    uint32_t   bufferCnt;      /**< Number of buffers */
    CodecBufferInfo *buffers;  /**< Pointer to the buffer description. For details, see {@link CodecBufferInfo}. */
    int64_t    timeStamp;      /**< Output timestamp */
    uint32_t   sequence;       /**< Corresponding input sequence number */
    uint32_t   flag;           /**< Output flag */
    CodecType  type;           /**< Codec type */
    void       *vendorPrivate; /**< Private information about a device vendor */
} CodecOutputInfo;

/**
 * @brief Enumerates MIME types.
 */
typedef enum {
    MEDIA_MIMETYPE_IMAGE_JPEG = 0,        /**< JPEG image */
    MEDIA_MIMETYPE_VIDEO_AVC,             /**< H.264 video */
    MEDIA_MIMETYPE_VIDEO_HEVC,            /**< H.265 video */

    MEDIA_MIMETYPE_AUDIO_FIRST = 0x10000, /**< Dummy id pointing at the start of audio codecs */
    MEDIA_MIMETYPE_AUDIO_AAC = 0x10000,   /**< AAC audio */
    MEDIA_MIMETYPE_AUDIO_G711A,           /**< G711A audio */
    MEDIA_MIMETYPE_AUDIO_G711U,           /**< G711U audio */
    MEDIA_MIMETYPE_AUDIO_G726,            /**< G726 audio */
    MEDIA_MIMETYPE_AUDIO_PCM,             /**< PCM audio */
    MEDIA_MIMETYPE_AUDIO_MP3,             /**< MP3 audio */
    MEDIA_MIMETYPE_INVALID,               /**< Invalid MIME type */
} AvCodecMime;

/**
 * @brief Enumerates codec profiles.
 */
typedef enum {
    INVALID_PROFILE = 0,               /**< Invalid profile */
    AAC_LC_PROFILE = 0x1000,           /**< AAC-Low Complex */
    AAC_MAIN_PROFILE,                  /**< AAC-Main */
    AAC_HE_V1_PROFILE,                 /**< HEAAC,  AAC+, or AACPlusV1 */
    AAC_HE_V2_PROFILE,                 /**< AAC++ or AACPlusV2 */
    AAC_LD_PROFILE,                    /**< AAC-Low Delay */
    AAC_ELD_PROFILE,                   /**< AAC-Enhanced Low Delay */
    AVC_BASELINE_PROFILE = 0x2000,     /**< H.264 Baseline */
    AVC_MAIN_PROFILE,                  /**< H.264 Main */
    AVC_HIGH_PROFILE,                  /**< H.264 High */
    HEVC_MAIN_PROFILE = 0x3000,        /**< H.265 Main */
    HEVC_MAIN_10_PROFILE,              /**< H.265 Main 10 */
} Profile;

/**
 * @brief Enumerates codec levels.
 */
typedef enum {
    INVALID_LEVEL = 0,                 /**< Invalid level */
    AVC_LEVEL_1 = 0x1000,              /**< H.264 level 1 */
    HEVC_LEVEL_MAIN_1 = 0x2000,        /**< H.265 Main level 1 */
    HEVC_LEVEL_MAIN_2,                 /**< H.265 Main level 2 */
} Level;

/**
* @brief Defines the alignment.
 */
typedef struct {
    int widthAlginment;  /**< Value to align with the width */
    int heightAlginment; /**< Value to align with the height */
} Alginment;

/**
 * @brief Defines a rectangle.
 */
typedef struct {
    int32_t width;  /**< Width */
    int32_t height; /**< Height */
} Rect;

/**
 * @brief Defines a range.
 */
typedef struct {
    int32_t min; /**< Lower end of the range */
    int32_t max; /**< Upper end of the range */
} RangeValue;

/**
 * @brief Enumerates allocation modes of input and output buffers.
 */
typedef enum {
    ALLOCATE_INPUT_BUFFER_CODEC  = 0x1, /**< Input buffer allocated within the Codec module */
    ALLOCATE_INPUT_BUFFER_USER   = 0x2, /**< Input buffer allocated by an external user */
    ALLOCATE_OUTPUT_BUFFER_CODEC = 0x4, /**< Output buffer allocated within the Codec module */
    ALLOCATE_OUTPUT_BUFFER_USER  = 0x8, /**< Output buffer allocated by an external user */
} AllocateBufferMode;

/**
 * @brief Enumerates playback capabilities.
 */
typedef enum {
    ADAPTIVE_PLAYBACK  = 0x1, /**< Adaptive playback */
    SECURE_PLAYBACK   = 0x2,  /**< Secure playback */
    TUNNEL_PLAYBACK   = 0x4,  /**< Tunnel playback */
} CapsMask;

/**
 * @brief Defines the video codec port capability.
 */
#define PIXEL_FMT_NUM 16 /**< Indicates the array size of supported pixel formats */
#define LEVEL_NUM 8 /**< Indicates the array size of supported video codec level */
typedef struct {
    Rect minSize;                            /**< Minimum resolution supported */
    Rect maxSize;                            /**< Maximum resolution supported */
    Alginment whAlignment;                   /**< Value to align with the width and height */
    int32_t supportPixelFmts[PIXEL_FMT_NUM]; /**< Supported pixel formats, array is terminated by
                                                  <b> PIXEL_FORMAT_INVALID</b> */
    int32_t supportLevels[LEVEL_NUM];     /**< Supported levels, array is terminated by <b> INVALID_LEVEL</b> */
} VideoPortCap;

/**
 * @brief Defines the audio codec port capability.
 */
#define SAMPLE_FMT_NUM 12 /**< Indicates the array size of supported audio sample formats */
#define SAMPLE_RATE_NUM 16 /**< Indicates the array size of supported audio sample rate */
#define CHANNEL_NUM 16 /**< Indicates the array size of supported audio channel count */
typedef struct {
    int32_t sampleFormats[SAMPLE_FMT_NUM]; /**< Supported audio sample formats, array is terminated by
                                                <b> AUDIO_SAMPLE_FMT_INVALID</b> */
    int32_t sampleRate[SAMPLE_RATE_NUM];   /**< Supported audio sample rate, array is terminated by
                                                <b> AUD_SAMPLE_RATE_INVALID</b> */
    int32_t channelCount[CHANNEL_NUM];     /**< Supported audio channel count, array is terminated by <b> -1</b> */
} AudioPortCap;

/**
 * @brief Defines the codec capability.
 */
#define PROFILE_NUM 16 /**< Indicates the array size of supported profile */
typedef struct {
    const char* name;
    AvCodecMime mime;                     /**< MIME type */
    CodecType type;                       /**< Codec type */
    int32_t supportProfiles[PROFILE_NUM]; /**< Supported profiles, array is terminated by <b> INVALID_PROFILE</b> */
    bool isSoftwareCodec;                 /**< Software codec or hardware codec */
    uint32_t capsMask;                    /**< Capability mask. For details, see {@link CapsMask}. */
    uint32_t allocateMask;                /**< Buffer allocation mode. For details, see {@link AllocateBufferMode}. */
    RangeValue inputBufferNum;            /**< Range number of input buffers required for running */
    RangeValue outputBufferNum;           /**< Range number of output buffers required for running */
    RangeValue bitRate;                   /**< Range bit rate supported */
    int32_t bufferSize;                   /**< Min size of external user buffer */
    union {
        VideoPortCap video;
        AudioPortCap audio;
    } Port;
} CodecCapbility;

/**
 * @brief Enumerates event types.
 */
typedef enum {
    EVENT_ERROR,            /**< Event error */
    EVENT_FLUSH_COMPLETE,    /**< Buffer flush completed */
    EVENT_STOP_COMPLETE,     /**< Codec stopped */
    EVENT_OUT_FORMAT_CHANGED, /**< Output format changed */
    EVENT_MAX = 0x1FFFFFFF  /**< Maximum event value */
} EventType;

/**
 * @brief Redefines the unsigned pointer type, which is used for pointer conversion.
 */
typedef uintptr_t UINTPTR;

/**
 * @brief Defines callbacks and their parameters.
 */
typedef struct {
    /**
     * @brief Reports an event.
     *
     * Reports event errors and output format changes.
     *
     * @param userData Indicates upper-layer data, which is generally
     * an upper-layer instance passed when this callback is set.
     * @param EVENTTYPE Indicates the event type.
     * @param length Indicates the the length of eventData array. This parameter is optional.
     * @param eventData Indicates the pointer to data contained in the reported event. This parameter is optional.
     * @return Returns <b>0</b> if the operation is successful; returns a non-zero value otherwise.
     */
    int (*OnEvent)(UINTPTR userData, EventType event, uint32_t length, char eventData[]);

    /**
     * @brief Reports that the input data has been used.
     *
     * This callback is invoked in asynchronous mode.
     *
     * @param userData Indicates upper-layer data, which is generally
     * an upper-layer instance passed when this callback is set.
     * @param pBuffer Indicates the pointer to the input data that has been used.
     * @return Returns <b>0</b> if the operation is successful; returns a non-zero value otherwise.
     */
    int (*InputBufferAvailable)(UINTPTR userData, CodecInputInfo *inBuf);

    /**
     * @brief Reports that the output is complete.
     *
     * This callback is invoked in asynchronous mode.
     *
     * @param userData Indicates upper-layer data, which is generally
     * an upper-layer instance passed when this callback is registered.
     * @param pBuffer Indicates the pointer to the output data that has been generated.
     * @return Returns <b>0</b> if the operation is successful; returns a non-zero value otherwise.
     */
    int (*OutputBufferAvailable)(UINTPTR userData, CodecOutputInfo *outBuf);
} CodecCallback;

/**
 * @brief Enumerates input and output types.
 */
typedef enum {
    INPUT_TYPE,  /**< Input */
    OUTPUT_TYPE, /**< Output */
    ALL_TYPE,    /**< Input and output */
} DirectionType;

/**
 * @brief Enumerates allocation types.
 */
typedef enum {
    INTERNAL, /**< Internal */
    EXTERNAL, /**< External */
} BufferMode;

/**
 * @brief Enumerates codec error types.
 */
enum {
    CODEC_SUCCESS = 0,               /**< success */
    CODEC_ERR_STREAM_BUF_FULL = 100, /**< Elementary stream buffer queue is full. */
    CODEC_ERR_FRAME_BUF_EMPTY,       /**< Frame buffer queue is empty. */
    CODEC_RECEIVE_EOS,               /**< End of streams */
    CODEC_ERR_INVALID_OP,            /**< Invalid operation */
    CODEC_ERR_UNKNOWN,                 /**< unkown error */
    CODEC_ERR_INVALID_PARAMETER,
    CODEC_ERR_AGAIN,
    CODEC_ERR_NO_MEMORY,
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* CODEC_TYPE_H */
/** @} */