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

#define HST_LOG_TAG "Hdi_Ff_Au_Decoder"

#include "audio_ffmpeg_decoder_hdi_pluign.h"

#include <map>
#include <vector>
#include "plugin/core/codec_adapter_params_map.h"
#include "foundation/log.h"
#include "hdf_base.h"
#include "plugins/ffmpeg_adapter/utils/ffmpeg_utils.h"
#include "utils/blocking_queue.h"

namespace {
using namespace OHOS::Media::Plugin;


//const std::map<AVCodecID, ::AvCodecRole> g_idRoleMap = {
//    {AV_CODEC_ID_MP3, ::AvCodecRole::MEDIA_ROLETYPE_AUDIO_MP3},
//    {AV_CODEC_ID_AAC, ::AvCodecRole::MEDIA_ROLETYPE_AUDIO_AAC},
//};

// bool indicates whether decoder or not
//const std::tuple<AVMediaType, bool, ::CodecType> g_mediaTypeMap[] = {
//    {AVMediaType::AVMEDIA_TYPE_AUDIO, true, ::CodecType::AUDIO_DECODER},
//    {AVMediaType::AVMEDIA_TYPE_AUDIO, false, ::CodecType::AUDIO_ENCODER},
//    {AVMediaType::AVMEDIA_TYPE_VIDEO, true, ::CodecType::VIDEO_DECODER},
//    {AVMediaType::AVMEDIA_TYPE_VIDEO, false, ::CodecType::VIDEO_ENCODER},
//};

const std::pair<AVSampleFormat, ::AudioSampleFormat> g_sampleFormatMap[] = {
    {AV_SAMPLE_FMT_U8, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_U8},
    {AV_SAMPLE_FMT_S16, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_S16},
    {AV_SAMPLE_FMT_S32, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_S32},
    {AV_SAMPLE_FMT_FLT, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_FLOAT},
    {AV_SAMPLE_FMT_DBL, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_DOUBLE},
    {AV_SAMPLE_FMT_U8P, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_U8P},
    {AV_SAMPLE_FMT_S16P, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_S16P},
    {AV_SAMPLE_FMT_S32P, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_S32P},
    {AV_SAMPLE_FMT_FLTP, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_FLOATP},
    {AV_SAMPLE_FMT_DBLP, ::AudioSampleFormat::AUDIO_SAMPLE_FMT_DOUBLEP},
};

/**
 * translate type T into type U
 *
 * @tparam T
 * @tparam U
 * @return success to translate
 */
template<typename T, typename U,
         typename std::enable_if<!std::is_same<typename std::decay<T>::type,
         typename std::decay<U>::type>::value, bool>::type = true>
bool Translates(const T&, U&);

/**
 * if T and U are the same types, always assigns directly and returns true
 *
 * @tparam T
 * @tparam U
 * @param src
 * @param dest
 * @return
 */
template<typename T, typename U,
         typename std::enable_if<std::is_same<typename std::decay<T>::type,
         typename std::decay<U>::type>::value, bool>::type = true>
bool Translates(const T& src, U& dest)
{
    dest = src;
    return true;
}

template<typename T, typename U>
bool TranslatesByMap(const T& t, U& u, const std::pair<T, U>* transMap, size_t mapSize)
{
    for (size_t cnt = 0; cnt < mapSize; cnt++) {
        if (t == transMap[cnt].first) {
            u = transMap[cnt].second;
            return true;
        }
    }
    return false;
}

template<typename T, typename U>
bool ReverseTranslatesByMap(const U& u, T& t, const std::pair<T, U>* transMap, size_t mapSize)
{
    for (size_t cnt = 0; cnt < mapSize; cnt++) {
        if (u == transMap[cnt].second) {
            t = transMap[cnt].first;
            return true;
        }
    }
    return false;
}

template<>
bool Translates(const AVSampleFormat& ffFormat, ::AudioSampleFormat& hFormat)
{
    return TranslatesByMap(ffFormat, hFormat, g_sampleFormatMap,
                           sizeof(g_sampleFormatMap) / sizeof (g_sampleFormatMap[0]));
}

template<>
bool Translates(const ::AudioSampleFormat& hFormat, AVSampleFormat& ffFormat)
{
    return ReverseTranslatesByMap(hFormat, ffFormat, g_sampleFormatMap,
                                  sizeof(g_sampleFormatMap) / sizeof (g_sampleFormatMap[0]));
}

uint32_t GetWidth(AVSampleFormat sampleFormat)
{
    switch (sampleFormat) {
        case AV_SAMPLE_FMT_U8P:
        case AV_SAMPLE_FMT_U8:
            return 1;
        case AV_SAMPLE_FMT_S16P:
        case AV_SAMPLE_FMT_S16:
            return 2; // 2
        case AV_SAMPLE_FMT_S32P:
        case AV_SAMPLE_FMT_S32:
        case AV_SAMPLE_FMT_FLTP:
        case AV_SAMPLE_FMT_FLT:
            return 4; // 4
        case AV_SAMPLE_FMT_DBLP:
        case AV_SAMPLE_FMT_DBL:
        case AV_SAMPLE_FMT_S64P:
        case AV_SAMPLE_FMT_S64:
            return 8; // 8
        default:
            MEDIA_LOG_W("not supported right now");
            return 1;
    }
}

#define CAST_HANDLE_AND_CALL(handle, operator, ...) \
do { \
    if (handle == nullptr) { \
    return HDF_ERR_INVALID_PARAM; \
    } \
    return handle->operator(__VA_ARGS__); \
} while (0)
}

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
AudioFfmpegDecoderHdiPlugin* handle {nullptr};
CODEC_PACKAGE_DEFINITION(HdiTest_Ffmpeg, OHOS::Media::Plugin::LicenseType::APACHE_V2, 50);

int32_t CodecCreateComponent(struct CodecComponentType** component, char* compName, void* appData,
                             int32_t appDataSize, struct CodecCallbackType* callbacks)
{
    (void)appData;
    (void)appDataSize;
    (void)callbacks;
    if (g_codecMap.count(compName) == 0) {
        return HDF_ERR_INVALID_PARAM;
    }
    auto tmp = new (std::nothrow) CodecComponentType;
    handle = new (std::nothrow) AudioFfmpegDecoderHdiPlugin(g_codecMap.find(compName)->second);
    if (tmp == nullptr || handle == nullptr) {
        return HDF_ERR_MALLOC_FAIL;
    }
    int32_t ret = handle->Init();
    if (ret == HDF_SUCCESS) {
        *component = tmp;
    } else {
        delete tmp;
    }
    return ret;
}

static int32_t CodecDestoryComponent(struct CodecComponentType* component)
{
    if (component != nullptr) {
        delete component;
    }
    if (handle != nullptr) {
        delete handle;
    }
    return HDF_SUCCESS;
}

static int32_t CodecGetComponentVersion(struct CodecComponentType *self, struct CompVerInfo *verInfo)
{
    return -1;
}
static int32_t CodecSendCommand(struct CodecComponentType *self, enum OMX_COMMANDTYPE cmd, uint32_t param,
                                int8_t *cmdData, uint32_t cmdDataLen)
{
    return -1;
}
static int32_t CodecGetParameter(struct CodecComponentType *self, uint32_t paramIndex, int8_t *paramStruct,
                                 uint32_t paramStructLen)
{
    return -1;
}
static int32_t CodecSetParameter(struct CodecComponentType* self, uint32_t index, int8_t* paramStruct,
                                 uint32_t paramStructLen)
{
    CAST_HANDLE_AND_CALL(handle, SetParameter, index, paramStruct, paramStructLen);
}
static int32_t CodecGetConfig(struct CodecComponentType* self, uint32_t index, int8_t* cfgStruct, uint32_t cfgStructLen)
{
    return -1;
}
static int32_t CodecSetConfig(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct, uint32_t cfgStructLen)
{
    return -1;
}
static int32_t CodecGetExtensionIndex(struct CodecComponentType *self, const char *paramName, uint32_t *indexType)
{
    return -1;
}
static int32_t CodecGetState(struct CodecComponentType *self, enum OMX_STATETYPE *state)
{
    return -1;
}
static int32_t CodecComponentTunnelRequest(struct CodecComponentType *self, uint32_t port, int32_t tunneledComp,
                                           uint32_t tunneledPort, struct OMX_TUNNELSETUPTYPE *tunnelSetup)
{
    return -1;
}
static int32_t CodecUseBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer)
{
    return -1;
}
static int32_t CodecAllocateBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer)
{
    return -1;
}
static int32_t CodecFreeBuffer(struct CodecComponentType *self, uint32_t portIndex, const struct OmxCodecBuffer *buffer)
{
    return -1;
}
static int32_t CodecEmptyThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer)
{
    return -1;
}
static int32_t CodecFillThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer)
{
    return -1;
}
static int32_t CodecSetCallbacks(struct CodecComponentType *self, struct CodecCallbackType *callback,
                                 int8_t *appData, uint32_t appDataLen)
{
    return -1;
}
static int32_t CodecComponentDeInit(struct CodecComponentType *self)
{
    return -1;
}
static int32_t CodecUseEglImage(struct CodecComponentType *self, struct OmxCodecBuffer *buffer, uint32_t portIndex,
                                int8_t *eglImage, uint32_t eglImageLen)
{
    return -1;
}
static int32_t CodecComponentRoleEnum(struct CodecComponentType *self, uint8_t *role, uint32_t roleLen, uint32_t index)
{
    return -1;
}

static int32_t CodecQueueInput(CODEC_HANDLETYPE handle, const CodecInputInfo* inputData, uint32_t timeoutMs)
{
    CAST_HANDLE_AND_CALL(handle, QueueInput, inputData, timeoutMs);
}
static int32_t CodecDequeInput(CODEC_HANDLETYPE handle, uint32_t timeoutMs, CodecInputInfo* inputData)
{
    CAST_HANDLE_AND_CALL(handle, DequeueInput, timeoutMs, inputData);
}
static int32_t CodecQueueOutput(CODEC_HANDLETYPE handle, CodecOutputInfo* outInfo,
                                uint32_t timeoutMs, int releaseFenceFd)
{
    CAST_HANDLE_AND_CALL(handle, QueueOutput, outInfo, timeoutMs, releaseFenceFd);
}
static int32_t CodecDequeueOutput(CODEC_HANDLETYPE handle, uint32_t timeoutMs,
                                  int* acquireFd, CodecOutputInfo* outInfo)
{
    CAST_HANDLE_AND_CALL(handle, DequeueOutput, timeoutMs, acquireFd, outInfo);
}
void CopyIoInfo(const CodecOutputInfo* src, CodecOutputInfo* dest)
{
    size_t realLength = sizeof(CodecOutputInfo) + src->bufferCnt * sizeof(CodecBufferInfo);
    memcpy_s(dest, realLength, src, realLength);
}

AudioFfmpegDecoderHdiPlugin::AudioFfmpegDecoderHdiPlugin(std::shared_ptr<const AVCodec> codec) : avCodec_(std::move(codec)),
    cachedFrame_(av_frame_alloc(), [](AVFrame* fp) { av_frame_free(&fp);}) {}

AudioFfmpegDecoderHdiPlugin::~AudioFfmpegDecoderHdiPlugin()
{
    avCodecContext_.reset();
}

int32_t AudioFfmpegDecoderHdiPlugin::Init()
{
    if (avCodec_ == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    {
        OSAL::ScopedLock lock(avMutex_);
        if (avCodecContext_ != nullptr) {
            return HDF_SUCCESS;
        }
        auto context = avcodec_alloc_context3(avCodec_.get());
        if (context == nullptr) {
            MEDIA_LOG_E("cannot allocate codec context");
            return CODEC_ERR_UNKNOWN;
        }
        avCodecContext_ = std::shared_ptr<AVCodecContext>(context, [](AVCodecContext *ptr) {
            if (ptr != nullptr) {
                if (ptr->extradata) {
                    av_free(ptr->extradata);
                    ptr->extradata = nullptr;
                }
                avcodec_free_context(&ptr);
            }
        });
        avCodecContext_->workaround_bugs =
                static_cast<uint32_t>(avCodecContext_->workaround_bugs) | static_cast<uint32_t>(FF_BUG_AUTODETECT);
        avCodecContext_->err_recognition = 1;
    }
    return HDF_SUCCESS;
}

template<typename T>
bool AudioFfmpegDecoderHdiPlugin::FindInParameterThenAssign(T& target, ParamKey key, const Param* param, int paramCnt)
{
    bool ret = false;
    for (int cnt = 0; cnt < paramCnt; cnt++) {
        if (param[cnt].key == key && sizeof(T) == param[cnt].size) {
            target = *(reinterpret_cast<T*>(param[cnt].val));
            ret = true;
        }
    }
    if (!ret) {
        MEDIA_LOG_W("param key " PUBLIC_LOG_D32 " is not found or size not match", key);
    }
    return ret;
}

int32_t AudioFfmpegDecoderHdiPlugin::SetParameter(const Param *params, int paramCnt)
{
    if (params == nullptr || paramCnt <= 0) {
        return HDF_ERR_INVALID_PARAM;
    }
    uint32_t channels = 0;
    uint32_t sampleRate = 0;
    uint32_t bitRate = 0;
    ::AudioSampleFormat hFormat = AUDIO_SAMPLE_FMT_INVALID;
    bool findChannel = FindInParameterThenAssign(channels, ParamKey::KEY_CHANNEL_COUNT, params, paramCnt);
    bool findSampleRate = FindInParameterThenAssign(sampleRate, ParamKey::KEY_SAMPLE_RATE, params, paramCnt);
    bool findBitRate = FindInParameterThenAssign(bitRate, ParamKey::KEY_BITRATE, params, paramCnt);
    bool findSampleFormat = FindInParameterThenAssign(hFormat, ParamKey::KEY_AUDIO_SAMPLE_FORMAT, params, paramCnt);
    {
        OSAL::ScopedLock lock (avMutex_);
        if (avCodecContext_ == nullptr) {
            return HDF_ERR_INVALID_PARAM;
        }
        if (findChannel) {
            avCodecContext_->channels = channels;
        }
        if (findSampleRate) {
            avCodecContext_->sample_rate = sampleRate;
        }
        if (findBitRate) {
            avCodecContext_->bit_rate = bitRate;
        }
        if (findSampleFormat) {
            AVSampleFormat ffFormat;
            if (Translates(hFormat, ffFormat)) {
                avCodecContext_->sample_fmt = ffFormat;
            }
        }
    }
    return 0;
}

int32_t AudioFfmpegDecoderHdiPlugin::GetParameter(Param* params, int paramCnt)
{
    return -1;
}

int32_t AudioFfmpegDecoderHdiPlugin::Start()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    auto res = avcodec_open2(avCodecContext_.get(), avCodec_.get(), nullptr);
    if (res != 0) {
        MEDIA_LOG_E("avcodec open error " PUBLIC_LOG_S " when start decoder ", AVStrError(res).c_str());
        return CODEC_ERR_UNKNOWN;
    }
    return 0;
}

int32_t AudioFfmpegDecoderHdiPlugin::Stop()
{
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = HDF_SUCCESS;
    if (avCodecContext_ != nullptr) {
        auto res = avcodec_close(avCodecContext_.get());
        if (res != 0) {
            MEDIA_LOG_E("avcodec close error " PUBLIC_LOG_S " when stop decoder", AVStrError(res).c_str());
            ret = CODEC_ERR_UNKNOWN;
        }
    }
    return ret;
}

int32_t AudioFfmpegDecoderHdiPlugin::Flush(DirectionType directType)
{
    (void)directType;
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ != nullptr) {
        avcodec_flush_buffers(avCodecContext_.get());
    }
    return HDF_SUCCESS;
}

int32_t AudioFfmpegDecoderHdiPlugin::QueueInput(const CodecInputInfo *inputData, uint32_t timeoutMs)
{
    if (inputData != nullptr && inputData->bufferCnt == 0 && ((inputData->flag & STREAM_FLAG_EOS) == 0)) {
        MEDIA_LOG_E("empty input buffer without eos flag");
        return HDF_ERR_INVALID_PARAM;
    }
    {
        OSAL::ScopedLock lock(avMutex_);
        if (avCodecContext_ == nullptr) {
            return HDF_ERR_INVALID_PARAM;
        }
        return SendBufferLocked(inputData);
    }
}
int32_t AudioFfmpegDecoderHdiPlugin::DequeueInput(uint32_t timeoutMs, CodecInputInfo* inputData)
{
    return HDF_SUCCESS;
}

int32_t AudioFfmpegDecoderHdiPlugin::SendBufferLocked(const CodecInputInfo *inputData)
{
    AVPacket packet;
    bool eos = false;
    if (inputData == nullptr || (inputData->flag & STREAM_FLAG_EOS) != 0) {
        // eos buffer
        eos = true;
    } else {
        auto bufferInfo = inputData->buffers;
        auto ptr = reinterpret_cast<uint8_t *>(bufferInfo->buf);
        size_t bufferLength = bufferInfo->length;
        size_t bufferOffset = bufferInfo->offset;
        // pad to data if needed
        if (bufferLength % AV_INPUT_BUFFER_PADDING_SIZE != 0) {
            if (paddedBufferSize_ < bufferLength + AV_INPUT_BUFFER_PADDING_SIZE) {
                paddedBufferSize_ = bufferLength + AV_INPUT_BUFFER_PADDING_SIZE;
                paddedBuffer_.reserve(paddedBufferSize_);
                MEDIA_LOG_I("increase padded buffer size to " PUBLIC_LOG_ZU, paddedBufferSize_);
            }
            paddedBuffer_.assign(ptr + bufferOffset, ptr + bufferLength);
            paddedBuffer_.insert(paddedBuffer_.end(), AV_INPUT_BUFFER_PADDING_SIZE, 0);
            ptr = paddedBuffer_.data();
        }
        av_init_packet(&packet);
        packet.data = ptr;
        packet.size = bufferLength;
        packet.pts = inputData->timeStamp;
    }
    AVPacket* packetPtr = nullptr;
    if (!eos) {
        packetPtr = &packet;
    }
    auto ret = avcodec_send_packet(avCodecContext_.get(), packetPtr);
    if (ret == 0) {
        return HDF_SUCCESS;
    } else if (ret == AVERROR(EAGAIN)) {
        return CODEC_ERR_AGAIN;
    } else {
        MEDIA_LOG_E("send buffer error " PUBLIC_LOG_S, AVStrError(ret).c_str());
        return CODEC_ERR_UNKNOWN;
    }
}

int32_t AudioFfmpegDecoderHdiPlugin::QueueOutput(CodecOutputInfo *outInfo, uint32_t timeoutMs, int releaseFenceFd)
{
    if (outInfo == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    outBuffer_ = outInfo;
    return HDF_SUCCESS;
}

int32_t AudioFfmpegDecoderHdiPlugin::DequeueOutput(uint32_t timeoutMs, int *acquireFd, CodecOutputInfo *outInfo)
{
    auto ret = ReceiveBuffer();
    CopyIoInfo(outBuffer_, outInfo);
    return ret;
}

int32_t AudioFfmpegDecoderHdiPlugin::ReceiveBuffer()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    return ReceiveBufferLocked();
}

int32_t AudioFfmpegDecoderHdiPlugin::ReceiveBufferLocked()
{
    int32_t status;
    auto ret = avcodec_receive_frame(avCodecContext_.get(), cachedFrame_.get());
    if (ret >= 0) {
        MEDIA_LOG_D("receive one frame");
        status = WriteToBuffer(outBuffer_);
    } else if (ret == AVERROR_EOF) {
        MEDIA_LOG_I("eos received");
        outBuffer_->buffers->offset = 0;
        outBuffer_->buffers->length = 0;
        outBuffer_->flag = STREAM_FLAG_EOS;
        status = HDF_SUCCESS;
    } else if (ret == AVERROR(EAGAIN)) {
        status = CODEC_ERR_AGAIN;
    } else {
        MEDIA_LOG_E("audio decoder receive error: " PUBLIC_LOG_S, AVStrError(ret).c_str());
        status = CODEC_ERR_UNKNOWN;
    }
    av_frame_unref(cachedFrame_.get());
    return status;
}

int32_t AudioFfmpegDecoderHdiPlugin::WriteToBuffer(CodecOutputInfo* inputData)
{
    int32_t channels = cachedFrame_->channels;
    int32_t samples = cachedFrame_->nb_samples;
    auto sampleFormat = static_cast<AVSampleFormat>(cachedFrame_->format);
    int32_t bytePerSample = GetWidth(sampleFormat);
    int32_t outputSize = samples * bytePerSample * channels;
    auto ioInfoMem = inputData->buffers;
    if (ioInfoMem->capacity < outputSize) {
        MEDIA_LOG_W("output buffer size is not enough");
        return CODEC_ERR_NO_MEMORY;
    }

    auto destPtr = reinterpret_cast<uint8_t*>(inputData->buffers->buf);
    if (av_sample_fmt_is_planar(avCodecContext_->sample_fmt)) {
        int32_t planarSize = outputSize / channels;
        for (size_t idx = 0; idx < channels; idx++) {
            (void)memcpy_s(destPtr+ idx* planarSize, planarSize, cachedFrame_->extended_data[idx], planarSize);
        }
    } else {
        (void)memcpy_s(destPtr, outputSize, cachedFrame_->data[0], outputSize);
    }
    inputData->bufferCnt = 1;
    inputData->buffers->offset = 0;
    inputData->buffers->length = outputSize;
    inputData->buffers->type = BUFFER_TYPE_VIRTUAL;
    inputData->timeStamp = static_cast<uint64_t>(cachedFrame_->pts);
    return HDF_SUCCESS;
}
} // namespace Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS