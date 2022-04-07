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

#include <map>
#include <vector>
#include "audio_ffmpeg_decoder.h"
#include "foundation/log.h"
#include "plugins/ffmpeg_adapter/utils/ffmpeg_utils.h"
#include "utils/blocking_queue.h"

namespace {
using namespace OHOS::Media::Plugin;
std::map<std::string, std::shared_ptr<const AVCodec>> g_codecMap;
std::vector<CodecCapbility> g_allCapability;

const std::map<AVCodecID, ::AvCodecMime> g_idMimeMap = {
        {AV_CODEC_ID_MP3, ::AvCodecMime::MEDIA_MIMETYPE_AUDIO_MP3},
        {AV_CODEC_ID_AAC, ::AvCodecMime::MEDIA_MIMETYPE_AUDIO_AAC},
};

// bool indicates whether decoder or not
const std::tuple<AVMediaType, bool, ::CodecType> g_mediaTypeMap[] = {
        {AVMediaType::AVMEDIA_TYPE_AUDIO, true, ::CodecType::AUDIO_DECODER},
        {AVMediaType::AVMEDIA_TYPE_AUDIO, false, ::CodecType::AUDIO_ENCODER},
        {AVMediaType::AVMEDIA_TYPE_VIDEO, true, ::CodecType::VIDEO_DECODER},
        {AVMediaType::AVMEDIA_TYPE_VIDEO, false, ::CodecType::VIDEO_ENCODER},
};

const std::map<uint32_t, ::AudioSampleRate> g_sampleRateMap = {
        {8000, ::AudioSampleRate::AUD_SAMPLE_RATE_8000},
        {12000, ::AudioSampleRate::AUD_SAMPLE_RATE_12000},
        {11025, ::AudioSampleRate::AUD_SAMPLE_RATE_11025},
        {16000, ::AudioSampleRate::AUD_SAMPLE_RATE_16000},
        {22050, ::AudioSampleRate::AUD_SAMPLE_RATE_22050},
        {24000, ::AudioSampleRate::AUD_SAMPLE_RATE_24000},
        {32000, ::AudioSampleRate::AUD_SAMPLE_RATE_32000},
        {44100, ::AudioSampleRate::AUD_SAMPLE_RATE_44100},
        {48000, ::AudioSampleRate::AUD_SAMPLE_RATE_48000},
        {64000, ::AudioSampleRate::AUD_SAMPLE_RATE_64000},
        {96000, ::AudioSampleRate::AUD_SAMPLE_RATE_96000},
};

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
        typename std::enable_if
                <!std::is_same<typename std::decay<T>::type, typename std::decay<U>::type>::value, bool>::type = true>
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
        typename std::enable_if
                <std::is_same<typename std::decay<T>::type, typename std::decay<U>::type>::value, bool>::type = true>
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

void FillInAudioPortCap(AudioPortCap& portCap, const AVCodec* avCodec)
{
    size_t index = 0;
    if (avCodec->supported_samplerates != nullptr) {
        for (index = 0; avCodec->supported_samplerates[index] != 0 && index < SAMPLE_RATE_NUM; ++index) {
            if (g_sampleRateMap.count(avCodec->supported_samplerates[index]) != 0) {
                portCap.sampleRate[index] = g_sampleRateMap.find(avCodec->supported_samplerates[index])->second;
            }
        }
    }
    for (; index < SAMPLE_RATE_NUM; ++index) {
        portCap.sampleRate[index] = AUD_SAMPLE_RATE_INVALID;
    }
    if (avCodec->sample_fmts != nullptr) {
        for (index = 0; avCodec->sample_fmts[index] != AV_SAMPLE_FMT_NONE && index < SAMPLE_FMT_NUM; ++index) {
            ::AudioSampleFormat hFormat;
            if (Translates(avCodec->sample_fmts[index], hFormat)) {
                portCap.sampleFormats[index] = hFormat;
            }
        }
    }
    for (; index < SAMPLE_FMT_NUM; ++index) {
        portCap.sampleFormats[index] = AUDIO_SAMPLE_FMT_INVALID;
    }
    if (avCodec->channel_layouts != nullptr) {
        for (index = 0; avCodec->channel_layouts[index] != 0; ++index) {

        }
        // no interface for layout
    }
    for (index = 0; index < CHANNEL_NUM; index++) {
        portCap.channelCount[index] = -1;
    }
}

bool InitCapabilityByAvCodec(CodecCapbility& cap, const AVCodec* avCodec)
{
    if (g_idMimeMap.count(avCodec->id) == 0) {
        return false;
    }
    // codec type
    ::CodecType codecType;
    bool foundType = false;
    for (const auto& item : g_mediaTypeMap) {
        if (std::get<0>(item) == avCodec->type && std::get<1>(item) == av_codec_is_decoder(avCodec)) {
            foundType = true;
            codecType = std::get<2>(item);
            break;
        }
    }
    if (!foundType) {
        MEDIA_LOG_W("media type mismatch");
        return false;
    }
    cap.type = codecType;
    // codec name
    cap.name = avCodec->name;
    cap.mime = g_idMimeMap.find(avCodec->id)->second;
    for (int32_t& supportProfile : cap.supportProfiles) {
        supportProfile = INVALID_PROFILE;
    }
    cap.isSoftwareCodec = (avCodec->capabilities & AV_CODEC_CAP_HARDWARE) == 0;
    cap.capsMask = 0;
    cap.allocateMask = ALLOCATE_INPUT_BUFFER_USER | ALLOCATE_OUTPUT_BUFFER_USER;
    cap.inputBufferNum = {1,1};
    cap.outputBufferNum = {1,1};
    cap.bitRate = {0, INT32_MAX};
    cap.bufferSize = 1;
    FillInAudioPortCap(cap.Port.audio, avCodec);
    return true;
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
    return CODEC_ERR_INVALID_PARAMETER; \
    } \
    auto ptr = reinterpret_cast<AuFfmpegDecoder*>(handle); \
    return ptr->operator(__VA_ARGS__);\
} while (0)
}

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
CODEC_STORE_DEFINITION(ffmpeg, OHOS::Media::Plugin::LicenseType::APACHE_V2, 50);

int32_t CodecInit()
{
    const AVCodec* codec;
    void* ite = nullptr;
    MEDIA_LOG_I("registering audio decoders by codec interface");
    while ((codec = av_codec_iterate(&ite))) {
        if (!av_codec_is_decoder(codec) || codec->type != AVMEDIA_TYPE_AUDIO) {
            continue;
        }
        if (g_idMimeMap.count(codec->id) == 0) {
            MEDIA_LOG_D("codec %s(%s) is not supported right now", codec->name, codec->long_name);
            continue;
        }
        CodecCapbility codecCapability;
        if (InitCapabilityByAvCodec(codecCapability, codec)) {
            g_codecMap[codecCapability.name] = std::shared_ptr<AVCodec>(const_cast<AVCodec*>(codec), [](void* ptr) {});
            g_allCapability.emplace_back(codecCapability);
        }
    }
    return CODEC_SUCCESS;
}
int32_t CodecDeinit()
{
    g_codecMap.clear();
    g_allCapability.clear();
    return CODEC_SUCCESS;
}
int32_t CodecEnumerateCapability(uint32_t index, CodecCapbility* cap)
{
    if (index >= g_allCapability.size()) {
        return -1;
    }
    *cap = g_allCapability[index];
    return CODEC_SUCCESS;
}
int32_t CodecGetCapability(AvCodecMime mime, CodecType type, uint32_t Codecflags, CodecCapbility* cap)
{
    return -1;
}
int32_t CodecCreate(const char* name, CODEC_HANDLETYPE* handle)
{
    if (g_codecMap.count(name) == 0) {
        return CODEC_ERR_INVALID_PARAMETER;
    }
    auto tmp = new (std::nothrow) AuFfmpegDecoder(g_codecMap.find(name)->second);
    if (tmp == nullptr) {
        return CODEC_ERR_UNKNOWN;
    }
    int32_t ret = tmp->Init();
    if (ret == CODEC_SUCCESS) {
        *handle = tmp;
    } else {
        delete tmp;
    }
    return ret;
}
static int32_t CodecCreateByType(CodecType type, AvCodecMime mime, const Param *attr, int attrNum, CODEC_HANDLETYPE* handle)
{
    return -1;
}
static int32_t CodecDestroy(CODEC_HANDLETYPE handle)
{
    if (handle != nullptr) {
        delete reinterpret_cast<AuFfmpegDecoder*>(handle);
    }
    return CODEC_SUCCESS;
}
static int32_t CodecSetPortMode(CODEC_HANDLETYPE handle, AllocateBufferMode mode, BufferType type)
{
    return -1;
}
static int32_t CodecSetParameter(CODEC_HANDLETYPE handle, const Param* params, int paramCnt)
{
    CAST_HANDLE_AND_CALL(handle, SetParameter, params, paramCnt);
}
static int32_t CodecGetParameter(CODEC_HANDLETYPE handle, Param* params, int paramCnt)
{
    return -1;
}
static int32_t CodecStart(CODEC_HANDLETYPE handle)
{
    CAST_HANDLE_AND_CALL(handle, Start);
}
static int32_t CodecStop(CODEC_HANDLETYPE handle)
{
    CAST_HANDLE_AND_CALL(handle, Stop);
}
static int32_t CodecReset(CODEC_HANDLETYPE handle)
{
    CAST_HANDLE_AND_CALL(handle, Reset);
}
static int32_t CodecFlush(CODEC_HANDLETYPE handle)
{
    CAST_HANDLE_AND_CALL(handle, Flush);
}
static int32_t CodecQueueInput(CODEC_HANDLETYPE handle, const CodecIoInfo* inputData, uint32_t timeoutMs)
{
    CAST_HANDLE_AND_CALL(handle, QueueInput, inputData, timeoutMs);
}
static int32_t CodecDequeInput(CODEC_HANDLETYPE handle, uint32_t timeoutMs, CodecIoInfo* inputData)
{
    CAST_HANDLE_AND_CALL(handle, DequeueInput, timeoutMs, inputData);
}
static int32_t CodecQueueOutput(CODEC_HANDLETYPE handle, CodecIoInfo* outInfo, uint32_t timeoutMs, int releaseFenceFd)
{
    CAST_HANDLE_AND_CALL(handle, QueueOutput, outInfo, timeoutMs, releaseFenceFd);
}
static int32_t CodecDequeueOutput(CODEC_HANDLETYPE handle, uint32_t timeoutMs, int* acquireFd, CodecIoInfo* outInfo)
{
    CAST_HANDLE_AND_CALL(handle, DequeueOutput, timeoutMs, acquireFd, outInfo);
}
static int32_t CodecSetCallback(CODEC_HANDLETYPE handle, const CodecCallback* cb, UINTPTR instance)
{
    return -1;
}

void CopyIoInfo(const CodecIoInfo* src, CodecIoInfo* dest)
{
    size_t realLength = sizeof(CodecIoInfo) + src->bufferCnt * sizeof(CodecBufferInfo);
    memcpy_s(dest, realLength, src, realLength);
}

AuFfmpegDecoder::AuFfmpegDecoder(std::shared_ptr<const AVCodec> codec) : avCodec_(std::move(codec)),
    cachedFrame_(av_frame_alloc(), [](AVFrame* fp) { av_frame_free(&fp);}) {}

AuFfmpegDecoder::~AuFfmpegDecoder()
{
    avCodecContext_.reset();
}

int32_t AuFfmpegDecoder::Init()
{
    if (avCodec_ == nullptr) {
        return CODEC_ERR_INVALID_OP;
    }
    {
        OSAL::ScopedLock lock(avMutex_);
        if (avCodecContext_ != nullptr) {
            return CODEC_SUCCESS;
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
    return CODEC_SUCCESS;
}

template<typename T>
bool AuFfmpegDecoder::FindInParameterThenAssign(T& target, ParamKey key, const Param* param, int paramCnt)
{
    bool ret = false;
    for (int cnt = 0; cnt < paramCnt; cnt++) {
        if (param[cnt].key == key && sizeof(T) == param[cnt].size) {
            target = *(reinterpret_cast<T*>(param[cnt].val));
            ret = true;
        }
    }
    if (!ret) {
        MEDIA_LOG_W("param key %d is not found or size not match", key);
    }
    return ret;
}

int32_t AuFfmpegDecoder::SetParameter(const Param *params, int paramCnt)
{
    if (params == nullptr || paramCnt <= 0) {
        return CODEC_ERR_INVALID_PARAMETER;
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
            return CODEC_ERR_INVALID_OP;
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

int32_t AuFfmpegDecoder::Reset()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ == nullptr) {
        return CODEC_SUCCESS;
    }
    avCodecContext_->channels = 0;
    avCodecContext_->sample_rate = 0;
    avCodecContext_->bit_rate = 0;
    avCodecContext_->sample_fmt = AV_SAMPLE_FMT_NONE;
    return CODEC_SUCCESS;
}

int32_t AuFfmpegDecoder::GetParameter(Param* params, int paramCnt)
{
    return -1;
}

int32_t AuFfmpegDecoder::Start()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ == nullptr) {
        return CODEC_ERR_INVALID_OP;
    }
    auto res = avcodec_open2(avCodecContext_.get(), avCodec_.get(), nullptr);
    if (res != 0) {
        MEDIA_LOG_E("avcodec open error %s when start decoder ", AVStrError(res).c_str());
        return CODEC_ERR_UNKNOWN;
    }
    return 0;
}

int32_t AuFfmpegDecoder::Stop()
{
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = CODEC_SUCCESS;
    if (avCodecContext_ != nullptr) {
        auto res = avcodec_close(avCodecContext_.get());
        if (res != 0) {
            MEDIA_LOG_E("avcodec close error %s when stop decoder", AVStrError(res).c_str());
            ret = CODEC_ERR_UNKNOWN;
        }
    }
    return ret;
}

int32_t AuFfmpegDecoder::Flush()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ != nullptr) {
        avcodec_flush_buffers(avCodecContext_.get());
    }
    return CODEC_SUCCESS;
}

int32_t AuFfmpegDecoder::QueueInput(const CodecIoInfo *inputData, uint32_t timeoutMs)
{
    if (inputData != nullptr && inputData->bufferCnt == 0 && ((inputData->flag & STREAM_FLAG_EOS) == 0)) {
        MEDIA_LOG_E("empty input buffer without eos flag");
        return CODEC_ERR_INVALID_PARAMETER;
    }
    {
        OSAL::ScopedLock lock(avMutex_);
        if (avCodecContext_ == nullptr) {
            return CODEC_ERR_INVALID_OP;
        }
        return SendBufferLocked(inputData);
    }
}
int32_t AuFfmpegDecoder::DequeueInput(uint32_t timeoutMs, CodecIoInfo* inputData)
{
    return CODEC_SUCCESS;
}

int32_t AuFfmpegDecoder::SendBufferLocked(const CodecIoInfo *inputData)
{
    AVPacket packet;
    bool eos = false;
    if (inputData == nullptr || (inputData->flag & STREAM_FLAG_EOS) != 0) {
        // eos buffer
        eos = true;
    } else {
        auto bufferInfo = inputData->buffer[0];
        auto ptr = reinterpret_cast<uint8_t *>(bufferInfo.buf);
        size_t bufferLength = bufferInfo.length;
        size_t bufferOffset = bufferInfo.offset;
        // pad to data if needed
        if (bufferLength % AV_INPUT_BUFFER_PADDING_SIZE != 0) {
            if (paddedBufferSize_ < bufferLength + AV_INPUT_BUFFER_PADDING_SIZE) {
                paddedBufferSize_ = bufferLength + AV_INPUT_BUFFER_PADDING_SIZE;
                paddedBuffer_.reserve(paddedBufferSize_);
                MEDIA_LOG_I("increase padded buffer size to %zu", paddedBufferSize_);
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
        return CODEC_SUCCESS;
    } else if (ret == AVERROR(EAGAIN)) {
        return CODEC_ERR_AGAIN;
    } else {
        MEDIA_LOG_E("send buffer error %s", AVStrError(ret).c_str());
        return CODEC_ERR_UNKNOWN;
    }
}

int32_t AuFfmpegDecoder::QueueOutput(CodecIoInfo *outInfo, uint32_t timeoutMs, int releaseFenceFd)
{
    if (outInfo == nullptr) {
        return CODEC_ERR_INVALID_PARAMETER;
    }
    outBuffer_ = outInfo;
    return CODEC_SUCCESS;
}

int32_t AuFfmpegDecoder::DequeueOutput(uint32_t timeoutMs, int *acquireFd, CodecIoInfo *outInfo)
{
    auto ret = ReceiveBuffer();
    CopyIoInfo(outBuffer_, outInfo);
    return ret;
}

int32_t AuFfmpegDecoder::ReceiveBuffer()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodecContext_ == nullptr) {
        return CODEC_ERR_INVALID_OP;
    }
    return ReceiveBufferLocked();
}

int32_t AuFfmpegDecoder::ReceiveBufferLocked()
{
    int32_t status;
    auto ret = avcodec_receive_frame(avCodecContext_.get(), cachedFrame_.get());
    if (ret >= 0) {
        MEDIA_LOG_D("receive one frame");
        status = WriteToBuffer(outBuffer_);
    } else if (ret == AVERROR_EOF) {
        MEDIA_LOG_I("eos received");
        outBuffer_->buffer[0].offset = 0;
        outBuffer_->buffer[0].length = 0;
        outBuffer_->flag = STREAM_FLAG_EOS;
        status = CODEC_SUCCESS;
    } else if (ret == AVERROR(EAGAIN)) {
        status = CODEC_ERR_AGAIN;
    } else {
        MEDIA_LOG_E("audio decoder receive error: %s", AVStrError(ret).c_str());
        status = CODEC_ERR_UNKNOWN;
    }
    av_frame_unref(cachedFrame_.get());
    return status;
}

int32_t AuFfmpegDecoder::WriteToBuffer(CodecIoInfo* inputData)
{
    int32_t channels = cachedFrame_->channels;
    int32_t samples = cachedFrame_->nb_samples;
    auto sampleFormat = static_cast<AVSampleFormat>(cachedFrame_->format);
    int32_t bytePerSample = GetWidth(sampleFormat);
    int32_t outputSize = samples * bytePerSample * channels;
    auto ioInfoMem = inputData->buffer[0];
    if (ioInfoMem.capacity < outputSize) {
        MEDIA_LOG_W("output buffer size is not enough");
        return CODEC_ERR_NO_MEMORY;
    }

    auto destPtr = reinterpret_cast<uint8_t*>(inputData->buffer[0].buf);
    if (av_sample_fmt_is_planar(avCodecContext_->sample_fmt)) {
        int32_t planarSize = outputSize / channels;
        for (size_t idx = 0; idx < channels; idx++) {
            memcpy_s(destPtr+ idx* planarSize, planarSize, cachedFrame_->extended_data[idx], planarSize);
        }
    } else {
        memcpy_s(destPtr, outputSize, cachedFrame_->data[0], outputSize);
    }
    inputData->bufferCnt = 1;
    inputData->buffer[0].offset = 0;
    inputData->buffer[0].length = outputSize;
    inputData->buffer[0].type = BUFFER_TYPE_VIRTUAL;
    inputData->timeStamp = static_cast<uint64_t>(cachedFrame_->pts);
    return CODEC_SUCCESS;
}
} // namespace Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS