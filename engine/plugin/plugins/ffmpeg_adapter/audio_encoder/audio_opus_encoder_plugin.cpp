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

#define HST_LOG_TAG "Opus_Au_Encoder"

#include "audio_opus_encoder_plugin.h"

#include <chrono>
#include <securec.h>
#include <set>

#include "avcodec_codec_name.h"
#include "avcodec_errors.h"
#include "media_description.h"
#include "native_avcodec_base.h"
#include "native_avformat.h"
#include "native_avmemory.h"
#include "plugin/common/plugin_caps_builder.h"

namespace {
using namespace OHOS::Media::Plugin;
using namespace Ffmpeg;
void UpdatePluginDefinition(const OH_AVCodec *codec, CodecPluginDef &definition);

std::map<std::string, OH_AVCodec *> codecMap;
std::set<AVCodecID> g_supportedCodec = { AV_CODEC_ID_OPUS };

const size_t BUFFER_QUEUE_SIZE = 6;
constexpr int32_t CHANNEL_COUNT = 2;
constexpr int32_t SAM_RATE_COUNT = 48000;
constexpr int32_t BIT_RATE_COUNT = 150000;
constexpr int32_t BIT_PER_CODE_COUNT = 16;
constexpr int32_t COMPLEXITY_COUNT = 10;
constexpr int32_t SAMPLE_PER_FRAME = 960;
constexpr int32_t DEF_RANK = 100;
constexpr int32_t AUDIO_MPEG_VERSION = 4;
constexpr int32_t WAIT_TIME_OUT = 10;

std::shared_ptr<CodecPlugin> AuFfmpegEncoderCreator(const std::string &name)
{
    return std::make_shared<AudioOpusEncoderPlugin>(name);
}

Status RegisterAudioEncoderPlugins(const std::shared_ptr<Register> &reg)
{
    MEDIA_LOG_I("registering audio opus encoder plugin");
    OH_AVCodec *codec = OH_AudioEncoder_CreateByName(
        (OHOS::MediaAVCodec::AVCodecCodecName::AVCodecCodecName::AUDIO_ENCODER_OPUS_NAME).data());
    if (g_supportedCodec.find(AV_CODEC_ID_OPUS) == g_supportedCodec.end()) {
        MEDIA_LOG_I("codec AV_CODEC_ID_OPUS is not supported right now");
        return Status::ERROR_INVALID_PARAMETER;
    }

    CodecPluginDef definition;
    definition.name = "ffmpegAuEnc_opus";
    definition.pluginType = PluginType::AUDIO_ENCODER;
    definition.rank = DEF_RANK;
    definition.creator = AuFfmpegEncoderCreator;
    UpdatePluginDefinition(codec, definition);
    codecMap[definition.name] = codec;
    if (reg->AddPlugin(definition) != Status::OK) {
        MEDIA_LOG_W("register plugin opus failed");
    }
    return Status::OK;
}

void UnRegisterAudioEncoderPlugin()
{
    codecMap.clear();
}

void UpdateInCaps(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    CapabilityBuilder capBuilder;
    capBuilder.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    DiscreteCapability<uint32_t> values;
    values.push_back(static_cast<uint32_t>(SAM_RATE_COUNT));
    capBuilder.SetAudioSampleRateList(values);
    definition.inCaps.push_back(capBuilder.Build());
}

void UpdateOutCaps(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    CapabilityBuilder capBuilder;
    capBuilder.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_OPUS).SetAudioMpegVersion(AUDIO_MPEG_VERSION);
    definition.outCaps.push_back(capBuilder.Build());
}

void UpdatePluginDefinition(const OH_AVCodec *codec, CodecPluginDef &definition)
{
    UpdateInCaps(codec, definition);
    UpdateOutCaps(codec, definition);
}
} // namespace
PLUGIN_DEFINITION(OpusAudioEncoder, LicenseType::LGPL, RegisterAudioEncoderPlugins, UnRegisterAudioEncoderPlugin);

namespace OHOS {
namespace Media {
namespace Plugin {
namespace Ffmpeg {
AudioOpusEncoderPlugin::AudioOpusEncoderPlugin(std::string name) : CodecPlugin(std::move(name)) {}

AudioOpusEncoderPlugin::~AudioOpusEncoderPlugin()
{
    MEDIA_LOG_I("AudioOpusEncoderPlugin dtor");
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
    MEDIA_LOG_I("OnOutputFormatChanged received");
}

static void OnInputBufferAvailable(OH_AVCodec *codec, uint32_t index, OH_AVMemory *data, void *userData)
{
    MEDIA_LOG_D("OnInputBufferAvailable");
    (void)codec;
    AEncSignal *signal = static_cast<AEncSignal *>(userData);
    if (signal == nullptr) {
        MEDIA_LOG_E("signal is nullptr, No memory");
        return;
    }
    std::unique_lock<std::mutex> lock(signal->inMutex_);
    signal->inQueue_.push(index);
    signal->inBufferQueue_.push(data);
    signal->inCond_.notify_all();
}

static void OnOutputBufferAvailable(OH_AVCodec *codec, uint32_t index, OH_AVMemory *data, OH_AVCodecBufferAttr *attr,
    void *userData)
{
    MEDIA_LOG_D("OnOutputBufferAvailable");
    (void)codec;
    AEncSignal *signal = static_cast<AEncSignal *>(userData);
    if (signal == nullptr) {
        MEDIA_LOG_E("signal is nullptr, No memory");
        return;
    }
    std::unique_lock<std::mutex> lock(signal->outMutex_);
    signal->outQueue_.push(index);
    signal->outBufferQueue_.push(data);
    if (attr) {
        MEDIA_LOG_D("OnOutputBufferAvailable received, index:" PUBLIC_LOG_U32 ",  attr->size:" PUBLIC_LOG_D32
            ", attr->flags:" PUBLIC_LOG_U32 ", pts " PUBLIC_LOG_D64,
            index, attr->size, attr->flags, attr->pts);
        signal->attrQueue_.push(*attr);
    } else {
        MEDIA_LOG_E("OnOutputBufferAvailable error, attr is nullptr!");
    }
    signal->outCond_.notify_all();
}

Status AudioOpusEncoderPlugin::Init()
{
    {
        OSAL::ScopedLock lock(avMutex_);
        avCodec_ = OH_AudioEncoder_CreateByName(
            (OHOS::MediaAVCodec::AVCodecCodecName::AVCodecCodecName::AUDIO_ENCODER_OPUS_NAME).data());
        if (avCodec_ == nullptr) {
            MEDIA_LOG_E("opus encoder plugin avCodec is null, No memory");
            return Status::ERROR_NULL_POINTER;
        }
    }
    signal_ = new AEncSignal();
    cb_ = { &OnError, &OnOutputFormatChanged, &OnInputBufferAvailable, &OnOutputBufferAvailable };
    isFirstFrame_ = true;

    int32_t ret = OH_AudioEncoder_SetCallback(avCodec_, cb_, signal_);
    if (ret != 0) {
        MEDIA_LOG_E("Fatal: SetCallback fail");
        return Status::ERROR_UNKNOWN;
    }
    MEDIA_LOG_I("opus encoder plugin init success");
    return Status::OK;
}

Status AudioOpusEncoderPlugin::Deinit()
{
    MEDIA_LOG_I("Deinit enter.");
    OSAL::ScopedLock lock(avMutex_);
    OSAL::ScopedLock lock1(parameterMutex_);
    return DeInitLocked();
}

Status AudioOpusEncoderPlugin::DeInitLocked()
{
    MEDIA_LOG_I("DeInitLocked enter.");
    ResetLocked();
    delete signal_;
    signal_ = nullptr;
    OH_AudioEncoder_Destroy(avCodec_);
    return Status::OK;
}

Status AudioOpusEncoderPlugin::SetParameter(Tag tag, const ValueType &value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    audioParameter_.insert(std::make_pair(tag, value));
    MEDIA_LOG_I("set parameter " PUBLIC_LOG_S " on opus encoder plugin success", Plugin::GetTagStrName(tag));
    return Status::OK;
}

Status AudioOpusEncoderPlugin::GetParameter(Tag tag, ValueType &value)
{
    if (tag == Tag::REQUIRED_OUT_BUFFER_CNT) {
        value = static_cast<uint32_t>(BUFFER_QUEUE_SIZE);
        return Status::OK;
    }
    if (tag == Tag::AUDIO_SAMPLE_PER_FRAME) {
        value = static_cast<uint32_t>(SAMPLE_PER_FRAME);
        return Status::OK;
    }
    OSAL::ScopedLock lock(parameterMutex_);
    auto iter = audioParameter_.find(tag);
    if (iter == audioParameter_.end()) {
        MEDIA_LOG_E("Get parameter [ " PUBLIC_LOG_S " ] from encoder plugin fail, no this tag in map",
            Plugin::GetTagStrName(tag));
        return Status::ERROR_UNKNOWN;
    }
    value = audioParameter_[tag];
    MEDIA_LOG_I("GetParameter [ " PUBLIC_LOG_S " ] from opus encoder plugin success", Plugin::GetTagStrName(tag));
    return Status::OK;
}

Status AudioOpusEncoderPlugin::Prepare()
{
    OSAL::ScopedLock lock(avMutex_);
    if (avCodec_ == nullptr) {
        MEDIA_LOG_E("avCodec is nullptr!");
        return Status::ERROR_NULL_POINTER;
    }
    {
        OSAL::ScopedLock lock1(parameterMutex_);
        OH_AVFormat *format = OH_AVFormat_Create();
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_CHANNEL_COUNT.data(), CHANNEL_COUNT);
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_SAMPLE_RATE.data(), SAM_RATE_COUNT);
        OH_AVFormat_SetLongValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_BITRATE.data(), BIT_RATE_COUNT);
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_AUDIO_SAMPLE_FORMAT.data(),
            SAMPLE_S16LE);
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_BITS_PER_CODED_SAMPLE.data(),
            BIT_PER_CODE_COUNT);
        OH_AVFormat_SetIntValue(format, MediaAVCodec::MediaDescriptionKey::MD_KEY_COMPLIANCE_LEVEL.data(),
            COMPLEXITY_COUNT);
        if (Configure(format) != 0) {
            MEDIA_LOG_E("avCodec Configure encoder param fail.");
        }
    }
    MEDIA_LOG_I("opus encoder plugin prepare success");
    return Status::OK;
}

int32_t AudioOpusEncoderPlugin::Configure(OH_AVFormat *format)
{
    MEDIA_LOG_I("opus encoder plugin configure");
    return OH_AudioEncoder_Configure(avCodec_, format);
}

Status AudioOpusEncoderPlugin::ResetLocked()
{
    MEDIA_LOG_I("opus encoder plugin ResetLocked");
    audioParameter_.clear();
    OSAL::ScopedLock l(bufferMetaMutex_);
    bufferMeta_.reset();
    return Status::OK;
}

Status AudioOpusEncoderPlugin::Reset()
{
    MEDIA_LOG_I("opus encoder plugin Reset");
    OSAL::ScopedLock lock(avMutex_);
    OSAL::ScopedLock lock1(parameterMutex_);
    return ResetLocked();
}

Status AudioOpusEncoderPlugin::Start()
{
    MEDIA_LOG_I("opus encoder plugin Start");
    int32_t ret = OH_AudioEncoder_Start(avCodec_);
    if (ret != 0) {
        MEDIA_LOG_E("audio encoder plugin start fail");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusEncoderPlugin::Stop()
{
    MEDIA_LOG_I("opus encoder plugin Stop");
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = 0;
    if (!isStoped_) {
        ret = OH_AudioEncoder_Stop(avCodec_);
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

Status AudioOpusEncoderPlugin::Flush()
{
    MEDIA_LOG_I("Flush entered.");
    OSAL::ScopedLock lock(avMutex_);
    int32_t ret = OH_AudioEncoder_Flush(avCodec_);
    if (ret != 0) {
        MEDIA_LOG_E("audio decoder plugin Flush fail");
        return Status::ERROR_UNKNOWN;
    }
    if (outBuffer_) {
        outBuffer_.reset();
    }
    return Status::OK;
}

Status AudioOpusEncoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer> &inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue input buffer");
    (void)timeoutMs;
    if (inputBuffer == nullptr) {
        MEDIA_LOG_E("inputBuffer is null");
        return Status::ERROR_NULL_POINTER;
    }
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("encoder does not support fd buffer");
        return Status::ERROR_INVALID_DATA;
    }
    Status ret = Status::OK;
    {
        OSAL::ScopedLock lock(avMutex_);
        if (avCodec_ == nullptr) {
            MEDIA_LOG_E("avCodec is nullptr");
            return Status::ERROR_WRONG_STATE;
        }
        ret = SendBufferLocked(inputBuffer);
        if (ret == Status::OK || ret == Status::END_OF_STREAM) {
            if (inputBuffer->GetBufferMeta() == nullptr) {
                MEDIA_LOG_E("input buffer meta is null");
                return Status::ERROR_NULL_POINTER;
            }
            OSAL::ScopedLock l(bufferMetaMutex_);
            bufferMeta_ = inputBuffer->GetBufferMeta()->Clone();
        }
    }
    return ret;
}

Status AudioOpusEncoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer> &outputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("opus encoder plugin queueoutputbuffer");
    (void)timeoutMs;
    if (!outputBuffer) {
        MEDIA_LOG_E("outputBuffer is null");
        return Status::ERROR_NULL_POINTER;
    }
    outBuffer_ = outputBuffer;
    return SendOutputBuffer();
}

Status AudioOpusEncoderPlugin::SendOutputBuffer()
{
    MEDIA_LOG_D("sendoutputbuffer opus plugin");
    Status status = ReceiveBuffer();
    if (status == Status::OK || status == Status::END_OF_STREAM) {
        if (outBuffer_ == nullptr || dataCallback_ == nullptr) {
            MEDIA_LOG_E("outBuffer or dataCallback is nullptr");
            return Status::ERROR_NULL_POINTER;
        }
        {
            OSAL::ScopedLock l(bufferMetaMutex_);
            outBuffer_->UpdateBufferMeta(*bufferMeta_);
        }
        dataCallback_->OnOutputBufferDone(outBuffer_);
    }
    outBuffer_.reset();
    return status;
}

Status AudioOpusEncoderPlugin::SendBufferLocked(const std::shared_ptr<Buffer> &inputBuffer)
{
    bool eos = false;
    if (inputBuffer == nullptr || signal_ == nullptr || inputBuffer->GetMemory() == nullptr ||
        (inputBuffer->flag & BUFFER_FLAG_EOS) != 0) {
        eos = true;
        MEDIA_LOG_E("inputBuffer is null or eos buffer");
        return Status::ERROR_UNKNOWN;
    }

    std::unique_lock<std::mutex> lock(signal_->inMutex_);
    signal_->inCond_.wait(lock, [this]() { return signal_->inQueue_.size() > 0; });

    auto inputMemory = inputBuffer->GetMemory();
    uint32_t index = signal_->inQueue_.front();
    const uint8_t *srcBuffer = inputMemory->GetReadOnlyData();
    int32_t srcBufferLen = static_cast<int32_t>(inputMemory->GetSize());
    auto buffer = signal_->inBufferQueue_.front();
    int32_t destBufferLen = OH_AVMemory_GetSize(buffer);
    uint8_t *destBuffer = reinterpret_cast<uint8_t *>(OH_AVMemory_GetAddr(buffer));
    if (destBuffer == nullptr) {
        MEDIA_LOG_E("destBuffer from inBufferQueue is null");
        return Status::ERROR_NULL_POINTER;
    }

    int32_t ret = 0;
    if (!eos) {
        ret = memcpy_s(destBuffer, destBufferLen, srcBuffer, srcBufferLen);
        if (ret != EOK) {
            MEDIA_LOG_E("memcpy buffer error: " PUBLIC_LOG_D32, ret);
            return Status::ERROR_UNKNOWN;
        }
    }
    if (buffer == nullptr) {
        MEDIA_LOG_E("buffer is null");
        return Status::ERROR_NULL_POINTER;
    }
    OH_AVCodecBufferAttr info;
    info.size = srcBufferLen;
    info.offset = 0;

    if (isFirstFrame_) {
        info.flags = AVCODEC_BUFFER_FLAGS_CODEC_DATA;
        ret = OH_AudioEncoder_PushInputData(avCodec_, index, info);
        isFirstFrame_ = false;
    } else {
        info.flags = AVCODEC_BUFFER_FLAGS_NONE;
        ret = OH_AudioEncoder_PushInputData(avCodec_, index, info);
    }
    signal_->inQueue_.pop();
    signal_->inBufferQueue_.pop();
    if (ret != 0) {
        MEDIA_LOG_E("send buffer error");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusEncoderPlugin::ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo)
{
    MEDIA_LOG_D("ReceiveBufferLocked opus encoder plugin");
    if (signal_ == nullptr || ioInfo == nullptr || ioInfo->GetMemory() == nullptr) {
        MEDIA_LOG_E("signal_ or ioInfo buffer or ioInfo's memory is null");
        return Status::ERROR_NULL_POINTER;
    }

    if (signal_->outQueue_.empty()) {
        MEDIA_LOG_E("outQueue is empty");
        return Status::ERROR_UNKNOWN;
    }

    std::unique_lock<std::mutex> lock(signal_->outMutex_);
    signal_->outCond_.wait_for(lock, std::chrono::milliseconds(WAIT_TIME_OUT), [this]()
                               { return signal_->outQueue_.size() > 0; });

    uint32_t index = signal_->outQueue_.front();
    OH_AVCodecBufferAttr attr = signal_->attrQueue_.front();
    OH_AVMemory *data = signal_->outBufferQueue_.front();

    auto ioInfoMem = ioInfo->GetMemory();
    if (ioInfoMem->GetCapacity() < static_cast<size_t>(attr.size)) {
        MEDIA_LOG_E("buffer size is not enough");
        return Status::ERROR_NO_MEMORY;
    }

    if (data != nullptr) {
        ioInfoMem->Write(OH_AVMemory_GetAddr(data), attr.size);
        MEDIA_LOG_D("receive one frame data after opus encoder, size=" PUBLIC_LOG_D32, attr.size);
    }

    if (attr.flags == AVCODEC_BUFFER_FLAGS_EOS || attr.size == 0) {
        MEDIA_LOG_W("encode eos");
    }
    signal_->outBufferQueue_.pop();
    signal_->attrQueue_.pop();
    signal_->outQueue_.pop();
    if (OH_AudioEncoder_FreeOutputData(avCodec_, index) != 0) {
        MEDIA_LOG_E("FreeOutputData fail");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioOpusEncoderPlugin::ReceiveBuffer()
{
    MEDIA_LOG_D("opus encoder plugin receivebuffer");
    std::shared_ptr<Buffer> ioInfo = outBuffer_;
    if ((ioInfo == nullptr) || ioInfo->IsEmpty() || ioInfo->GetBufferMeta() == nullptr ||
        (ioInfo->GetBufferMeta()->GetType() != BufferMetaType::AUDIO)) {
        MEDIA_LOG_E("cannot fetch valid buffer to output");
        return Status::ERROR_UNKNOWN;
    }
    Status status = Status::OK;
    {
        OSAL::ScopedLock l(avMutex_);
        status = ReceiveBufferLocked(ioInfo);
    }
    return status;
}

std::shared_ptr<Allocator> AudioOpusEncoderPlugin::GetAllocator()
{
    MEDIA_LOG_I("GetAllocator from opus encoder plugin");
    return nullptr;
}
} // namespace Ffmpeg
} // namespace Plugin
} // namespace Media
} // namespace OHOS