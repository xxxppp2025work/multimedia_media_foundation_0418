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

#define HST_LOG_TAG "Opus_Au_Decoder"

#include "audio_opus_decoder_plugin.h"

#include <mutex>
#include <securec.h>
#include <set>
#include <vector>

#include "avcodec_codec_name.h"
#include "avcodec_errors.h"
#include "media_description.h"
#include "native_avcodec_audiodecoder.h"
#include "native_avcodec_base.h"
#include "native_avformat.h"
#include "native_avmemory.h"
#include "plugin/common/plugin_caps_builder.h"

namespace {
using namespace OHOS::Media::Plugin;
using namespace Ffmpeg;

enum AudioFmtType : int32_t {
    TYPE_AAC = 0,
    TYPE_FLAC = 1,
    TYPE_MP3 = 2,
    TYPE_VORBIS = 3,
    TYPE_AMRNB = 4,
    TYPE_AMRWB = 5,
    TYPE_OPUS = 6,
    TYPE_G711MU = 7,
    TYPE_MAX = 10,
};

constexpr uint32_t CHANNEL_COUNT = 2;
constexpr int64_t BITS_RATE[AudioFmtType::TYPE_MAX] = {199000, 261000, 60000, 320000};
constexpr uint32_t OPUS_SAMPLE_RATE = 48000;
constexpr int32_t SAMPLE_PER_FRAME = 960;
constexpr int32_t ChANNEL_LAYOUT = 3;
const size_t BUFFER_QUEUE_CNT = 6;
const size_t OUT_BUFFER_SIZE = 3840;
constexpr int32_t DECODER_DEF_RANK = 100;
constexpr int32_t DECODER_WAIT_TIME = 10;

void UpdatePluginDefinition(const OH_AVCodec *codec, CodecPluginDef &definition);

std::map<std::string, OH_AVCodec *> codecMap;
const std::set<AVCodecID> g_supportedCodec = { AV_CODEC_ID_OPUS };
std::map<AVCodecID, uint32_t> samplesPerFrameMap = {
    { AV_CODEC_ID_OPUS, 960 },
};

std::shared_ptr<CodecPlugin> AuOpusDecoderCreator(const std::string &name)
{
    return std::make_shared<AudioOpusDecoderPlugin>(name);
}

Status RegisterAudioDecoderPlugins(const std::shared_ptr<Register> &reg)
{
    MEDIA_LOG_I("registering audio opus decoder plugin");
    OH_AVCodec *codec = OH_AudioDecoder_CreateByName(
        (OHOS::MediaAVCodec::AVCodecCodecName::AVCodecCodecName::AUDIO_DECODER_OPUS_NAME).data());
    if (g_supportedCodec.find(AV_CODEC_ID_OPUS) == g_supportedCodec.end()) {
        MEDIA_LOG_E("codec AV_CODEC_ID_OPUS is not supported right now");
        return Status::ERROR_INVALID_PARAMETER;
    }

    CodecPluginDef definition;
    definition.name = "ffmpegAuDec_opus";
    definition.pluginType = PluginType::AUDIO_DECODER;
    definition.rank = DECODER_DEF_RANK;
    definition.creator = AuOpusDecoderCreator;
    UpdatePluginDefinition(codec, definition);
    codecMap[definition.name] = codec;
    if (reg->AddPlugin(definition) != Status::OK) {
        MEDIA_LOG_W("register plugin opus failed");
    }
    return Status::OK;
}

void UnRegisterAudioDecoderPlugin()
{
    codecMap.clear();
}

void UpdateInCaps(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    CapabilityBuilder capBuilder;
    capBuilder.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_OPUS);

    // set audio sample_rate param
    DiscreteCapability<uint32_t> values;
    values.push_back(OPUS_SAMPLE_RATE);
    capBuilder.SetAudioSampleRateList(values);

    // set audio channel_layout param
    DiscreteCapability<AudioChannelLayout> value;
    value.push_back(AudioChannelLayout(ChANNEL_LAYOUT));
    capBuilder.SetAudioChannelLayoutList(value);

    definition.inCaps.push_back(capBuilder.Build());
}

void UpdateOutCaps(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    CapabilityBuilder capBuilder;
    capBuilder.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    DiscreteCapability<AudioSampleFormat> values;
    values.push_back(AudioSampleFormat::S16);
    capBuilder.SetAudioSampleFormatList(values);
    definition.outCaps.push_back(capBuilder.Build());
}

void UpdatePluginDefinition(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    UpdateInCaps(codec, definition);
    UpdateOutCaps(codec, definition);
}
} // namespace
PLUGIN_DEFINITION(OpusAudioDecoder, LicenseType::LGPL, RegisterAudioDecoderPlugins, UnRegisterAudioDecoderPlugin);

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
AudioOpusDecoderPlugin::AudioOpusDecoderPlugin(std::string name) : CodecPlugin(std::move(name)) {}

AudioOpusDecoderPlugin::~AudioOpusDecoderPlugin()
{
    MEDIA_LOG_I("AudioOpusDecoderPlugin dtor");
}

static void OnError(OH_AVCodec *codec, int32_t errorCode, void *userData)
{
    (void)codec;
    (void)errorCode;
    (void)userData;
    MEDIA_LOG_E("Error received, errorCode: " PUBLIC_LOG_D32, errorCode);
}

static void OnOutputFormatChanged(OH_AVCodec *codec, OH_AVFormat *format, void *userData)
{
    (void)codec;
    (void)format;
    (void)userData;
    MEDIA_LOG_I("OnOutputFormatChanged opus plugin success");
}

static void OnInputBufferAvailable(OH_AVCodec *codec, uint32_t index, OH_AVMemory *data, void *userData)
{
    (void)codec;
    ADecSignal *signal = static_cast<ADecSignal *>(userData);
    if (signal == nullptr) {
        MEDIA_LOG_E("signal is nullptr, No memory");
        return;
    }
    std::unique_lock<std::mutex> lock(signal->inMutex_);
    signal->inQueue_.push(index);
    signal->inBufferQueue_.push(data);
    signal->inCond_.notify_all();
    MEDIA_LOG_D("opus decoder plugin OnInputBufferAvailable success");
}

static void OnOutputBufferAvailable(OH_AVCodec *codec, uint32_t index, OH_AVMemory *data, OH_AVCodecBufferAttr *attr,
    void *userData)
{
    (void)codec;
    ADecSignal *signal = static_cast<ADecSignal *>(userData);
    if (signal == nullptr) {
        MEDIA_LOG_E("signal is nullptr, No memory");
        return;
    }
    std::unique_lock<std::mutex> lock(signal->outMutex_);
    signal->outQueue_.push(index);
    signal->outBufferQueue_.push(data);
    if (attr) {
        signal->attrQueue_.push(*attr);
    } else {
        MEDIA_LOG_E("OnOutputBufferAvailable error, attr is nullptr!");
    }
    signal->outCond_.notify_all();
    MEDIA_LOG_D("opus decoder plugin success OnOutputBufferAvailable");
}

Status AudioOpusDecoderPlugin::Init()
{
    {
        OSAL::ScopedLock lock(avMutex_);
        avCodec_ = OH_AudioDecoder_CreateByName(
            (OHOS::MediaAVCodec::AVCodecCodecName::AVCodecCodecName::AUDIO_DECODER_OPUS_NAME).data());
        if (avCodec_ == nullptr) {
            MEDIA_LOG_E("opus decoder plugin avCodec is nullptr, No memory");
            return Status::ERROR_NULL_POINTER;
        }
    }

    {
        OSAL::ScopedLock lock1(parameterMutex_);
        audioParameter_[Tag::REQUIRED_OUT_BUFFER_CNT] = (uint32_t)BUFFER_QUEUE_CNT;
        audioParameter_[Tag::AUDIO_SAMPLE_PER_FRAME] = samplesPerFrameMap[AV_CODEC_ID_OPUS];
    }

    signal_ = new ADecSignal();
    cb_ = { &OnError, &OnOutputFormatChanged, &OnInputBufferAvailable, &OnOutputBufferAvailable };
    int32_t ret = OH_AudioDecoder_SetCallback(avCodec_, cb_, signal_);
    if (ret != 0) {
        MEDIA_LOG_E("Fatal: SetCallback fail");
        return Status::ERROR_UNKNOWN;
    }
    MEDIA_LOG_I("opus decoder plugin init success");
    return Status::OK;
}

Status AudioOpusDecoderPlugin::Deinit()
{
    MEDIA_LOG_I("Deinit enter.");
    OSAL::ScopedLock lock(avMutex_);
    OSAL::ScopedLock lock1(parameterMutex_);
    return DeInitLocked();
}

Status AudioOpusDecoderPlugin::DeInitLocked()
{
    MEDIA_LOG_I("DeInitLocked enter.");
    ResetLocked();
    delete signal_;
    signal_ = nullptr;
    OH_AudioDecoder_Destroy(avCodec_);
    return Status::OK;
}

Status AudioOpusDecoderPlugin::SetParameter(Tag tag, const ValueType &value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    audioParameter_.insert(std::make_pair(tag, value));
    MEDIA_LOG_I("set parameter " PUBLIC_LOG_S " on opus decoder plugin success", Plugin::GetTagStrName(tag));
    return Status::OK;
}

Status AudioOpusDecoderPlugin::GetParameter(Tag tag, ValueType &value)
{
    if (tag == Tag::REQUIRED_OUT_BUFFER_CNT) {
        value = static_cast<uint32_t>(BUFFER_QUEUE_CNT);
        return Status::OK;
    }

    if (tag == Tag::AUDIO_SAMPLE_PER_FRAME) {
        value = static_cast<uint32_t>(SAMPLE_PER_FRAME);
        return Status::OK;
    }

    if (tag == Tag::REQUIRED_OUT_BUFFER_SIZE) {
        value = static_cast<uint32_t>(OUT_BUFFER_SIZE);
        return Status::OK;
    }

    MEDIA_LOG_E("GetParameter [ " PUBLIC_LOG_S " ] from opus decoder plugin fail", Plugin::GetTagStrName(tag));
    return Status::OK;
}

Status AudioOpusDecoderPlugin::Prepare()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodec_ == nullptr) {
        MEDIA_LOG_E("avCodec is nullptr!");
        return Status::ERROR_NULL_POINTER;
    }
    {
        OSAL::ScopedLock lock1(parameterMutex_);
        OH_AVFormat *format = OH_AVFormat_Create();
        int32_t channelCount = CHANNEL_COUNT;
        int32_t sampleRate = OPUS_SAMPLE_RATE;
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT.data(), channelCount);
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE.data(), sampleRate);
        OH_AVFormat_SetLongValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE.data(),
            BITS_RATE[TYPE_OPUS]);
        if (Configure(format) != 0) {
            MEDIA_LOG_E("avCodec Configure encoder param fail.");
        }
    }
    MEDIA_LOG_I("opus decoder plugin prepare success");
    return Status::OK;
}

int32_t AudioOpusDecoderPlugin::Configure(OH_AVFormat *format)
{
    MEDIA_LOG_I("opus decoder plugin configure");
    return OH_AudioDecoder_Configure(avCodec_, format);
}

Status AudioOpusDecoderPlugin::ResetLocked()
{
    MEDIA_LOG_I("ResetLocked enter.");
    audioParameter_.clear();
    OSAL::ScopedLock l(bufferMetaMutex_);
    bufferMeta_.reset();
    return Status::OK;
}

Status AudioOpusDecoderPlugin::Reset()
{
    MEDIA_LOG_I("Reset enter.");
    OSAL::ScopedLock lock(avMutex_);
    OSAL::ScopedLock lock1(parameterMutex_);
    return ResetLocked();
}

Status AudioOpusDecoderPlugin::Start()
{
    MEDIA_LOG_I("opus decoder plugin start");
    int32_t ret = OH_AudioDecoder_Start(avCodec_);
    if (ret != 0) {
        MEDIA_LOG_E("audio decoder start fail");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusDecoderPlugin::Stop()
{
    MEDIA_LOG_I("Stop enter.");
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = 0;
    if (!isStoped_) {
        ret = OH_AudioDecoder_Stop(avCodec_);
    }

    if (ret != 0) {
        MEDIA_LOG_E("audio encoder stop fail");
        return Status::ERROR_UNKNOWN;
    }
    if (outBuffer_) {
        outBuffer_.reset();
    }
    isStoped_ = true;
    return Status::OK;
}

Status AudioOpusDecoderPlugin::Flush()
{
    MEDIA_LOG_I("Flush entered.");
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = OH_AudioDecoder_Flush(avCodec_);
    if (ret != 0) {
        MEDIA_LOG_E("audio decoder Flush fail");
        return Status::ERROR_UNKNOWN;
    }
    if (outBuffer_) {
        outBuffer_.reset();
    }
    return Status::OK;
}

Status AudioOpusDecoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer> &inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue input buffer");
    (void)timeoutMs;
    if (inputBuffer == nullptr) {
        MEDIA_LOG_E("inputBuffer is nullptr");
        return Status::ERROR_NULL_POINTER;
    }
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("Decoder does not support fd buffer.");
        return Status::ERROR_INVALID_DATA;
    }
    Status ret = Status::OK;
    {
        OSAL::ScopedLock lock(avMutex_);
        ret = SendBufferLocked(inputBuffer);
        if (ret == Status::OK || ret == Status::END_OF_STREAM) {
            OSAL::ScopedLock l(bufferMetaMutex_);
            if (inputBuffer->GetBufferMeta() == nullptr) {
                MEDIA_LOG_E("input buffer meta is null");
                return Status::ERROR_NULL_POINTER;
            }
            bufferMeta_ = inputBuffer->GetBufferMeta()->Clone();
        }
    }
    return ret;
}

Status AudioOpusDecoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer> &outputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue output buffer");
    (void)timeoutMs;
    if (!outputBuffer) {
        MEDIA_LOG_E("Queue out buffer is null.");
        return Status::ERROR_INVALID_PARAMETER;
    }
    outBuffer_ = outputBuffer;
    return SendOutputBuffer();
}

Status AudioOpusDecoderPlugin::SendOutputBuffer()
{
    MEDIA_LOG_D("send output buffer");
    Status status = ReceiveBuffer();
    if (status == Status::OK || status == Status::END_OF_STREAM) {
        if (outBuffer_ == nullptr || dataCallback_ == nullptr) {
            MEDIA_LOG_E("outBuffer or dataCallback is nullptr");
            return Status::ERROR_NULL_POINTER;
        }
        {
            OSAL::ScopedLock l(bufferMetaMutex_);
            FALSE_RETURN_V_MSG_E(outBuffer_ != nullptr, Status::ERROR_NULL_POINTER, "Send out buffer is null.");
            outBuffer_->UpdateBufferMeta(*bufferMeta_);
        }
        dataCallback_->OnOutputBufferDone(outBuffer_);
    }
    outBuffer_.reset();
    return status;
}

int32_t AudioOpusDecoderPlugin::HandleNormalInput(const uint32_t &index, const int64_t pts, const size_t size)
{
    OH_AVCodecBufferAttr info;
    info.size = size;
    info.offset = 0;
    info.pts = pts;

    int32_t ret = 0;
    if (isFirstFrame_) {
        info.flags = AVCODEC_BUFFER_FLAGS_CODEC_DATA;
        ret = OH_AudioDecoder_PushInputData(avCodec_, index, info);
        isFirstFrame_ = false;
    } else {
        info.flags = AVCODEC_BUFFER_FLAGS_NONE;
        ret = OH_AudioDecoder_PushInputData(avCodec_, index, info);
    }
    signal_->inQueue_.pop();
    signal_->inBufferQueue_.pop();
    MEDIA_LOG_D("HandleNormalInput success");
    return ret;
}

Status AudioOpusDecoderPlugin::SendBufferLocked(const std::shared_ptr<Buffer> &inputBuffer)
{
    if (inputBuffer == nullptr || signal_ == nullptr || inputBuffer->GetMemory() == nullptr) {
        MEDIA_LOG_E("inputBuffer or signal or inputbuffermemory is nullptr");
        return Status::ERROR_NULL_POINTER;
    }
    int64_t size = inputBuffer->GetMemory()->GetSize();
    int64_t pts = inputBuffer->GetMemory()->GetSize();

    std::unique_lock<std::mutex> lock(signal_->inMutex_);
    signal_->inCond_.wait(lock, [this]() { return signal_->inQueue_.size() > 0; });

    uint32_t index = signal_->inQueue_.front();
    auto inputMemory = inputBuffer->GetMemory();
    const uint8_t *srcBuffer = inputMemory->GetReadOnlyData();
    int32_t srcBufferLen = static_cast<int32_t>(inputMemory->GetSize());

    auto buffer = signal_->inBufferQueue_.front();
    int32_t destBufferLen = OH_AVMemory_GetSize(buffer);
    uint8_t *destBuffer = reinterpret_cast<uint8_t *>(OH_AVMemory_GetAddr(buffer));
    if (destBuffer == nullptr) {
        MEDIA_LOG_E("destBuffer from inBufferQueue is null");
        return Status::ERROR_NULL_POINTER;
    }

    MEDIA_LOG_D("send buffer, destBufferLen = " PUBLIC_LOG_D32 ", srcBufferLen = " PUBLIC_LOG_D32, destBufferLen,
        srcBufferLen);

    int32_t ret = memcpy_s(destBuffer, destBufferLen, srcBuffer, srcBufferLen);
    if (ret != EOK) {
        MEDIA_LOG_E("memcpy buffer error:" PUBLIC_LOG_D32, ret);
        return Status::ERROR_UNKNOWN;
    }

    ret = HandleNormalInput(index, pts, size);
    if (ret != 0) {
        MEDIA_LOG_E("Fatal error, exit");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusDecoderPlugin::ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo)
{
    if (ioInfo == nullptr || signal_ == nullptr || ioInfo->GetMemory() == nullptr) {
        MEDIA_LOG_E("ioInfo buffer or signal_ or ioInfo memory is null");
        return Status::ERROR_NULL_POINTER;
    }

    if (signal_->outQueue_.empty()) {
        MEDIA_LOG_E("outQueue is empty");
        return Status::ERROR_UNKNOWN;
    }

    std::unique_lock<std::mutex> lock(signal_->outMutex_);
    signal_->outCond_.wait_for(lock, std::chrono::milliseconds(DECODER_WAIT_TIME), [this]()
                               { return signal_->outQueue_.size() > 0; });

    uint32_t index = signal_->outQueue_.front();
    OH_AVCodecBufferAttr attr = signal_->attrQueue_.front();
    OH_AVMemory *data = signal_->outBufferQueue_.front();

    auto ioInfoMem = ioInfo->GetMemory();
    if (ioInfoMem->GetCapacity() < static_cast<size_t>(attr.size)) {
        MEDIA_LOG_E("buffer size is not enough");
        return Status::ERROR_NO_MEMORY;
    }
    if (attr.flags != AVCODEC_BUFFER_FLAGS_EOS && data != nullptr) {
        ioInfoMem->Write(OH_AVMemory_GetAddr(data), attr.size);
        MEDIA_LOG_D("receive one frame data after opus decoder, size=" PUBLIC_LOG_D32, attr.size);
    }

    if (attr.flags == AVCODEC_BUFFER_FLAGS_EOS) {
        MEDIA_LOG_W("decode eos");
    }
    signal_->outBufferQueue_.pop();
    signal_->attrQueue_.pop();
    signal_->outQueue_.pop();
    if (OH_AudioDecoder_FreeOutputData(avCodec_, index) != 0) {
        MEDIA_LOG_E("FreeOutputData fail");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusDecoderPlugin::ReceiveBuffer()
{
    std::shared_ptr<Buffer> ioInfo = outBuffer_;
    if (ioInfo == nullptr || ioInfo->IsEmpty() || ioInfo->GetBufferMeta() == nullptr ||
        ioInfo->GetBufferMeta()->GetType() != BufferMetaType::AUDIO) {
        MEDIA_LOG_W("cannot fetch valid buffer to output");
        return Status::ERROR_NO_MEMORY;
    }
    Status status;
    {
        OSAL::ScopedLock l(avMutex_);
        status = ReceiveBufferLocked(ioInfo);
    }
    return status;
}

std::shared_ptr<Allocator> AudioOpusDecoderPlugin::GetAllocator()
{
    MEDIA_LOG_I("get allocator from opus decoder plugin");
    return nullptr;
}
} // Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS