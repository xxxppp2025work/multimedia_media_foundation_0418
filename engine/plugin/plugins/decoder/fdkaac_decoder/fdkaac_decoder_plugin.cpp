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

#define HST_LOG_TAG "FDKAACDecoderPlugin"

#include "fdkaac_decoder_plugin.h"
#include <cstring>
#include <map>
#include <set>
#include "utils/constants.h"
#include "utils/memory_helper.h"
#include "foundation/log.h"

#include "plugin/common/plugin_audio_tags.h"
#include "plugin/common/plugin_buffer.h"
#include "plugin/interface/codec_plugin.h"
#include "securec.h"

namespace {
    using namespace OHOS::Media::Plugin;
    void UpdatePluginDefinition(CodecPluginDef& definition);
    constexpr int8_t RANK_MAX = 100;
    constexpr uint32_t BUFFER_ITEM_CNT = 6;

    std::shared_ptr<CodecPlugin> FDKAACDecoderCreator(const std::string& name)
    {
        return std::make_shared<FDKAACDecoderPlugin>(name);
    }

    Status RegisterDecoderPlugin(const std::shared_ptr<Register>& reg)
    {
        MEDIA_LOG_D("RegisterPlugins called.");
        if (!reg) {
            MEDIA_LOG_E("RegisterPlugins failed due to null pointer for reg.");
            return Status::ERROR_INVALID_PARAMETER;
        }

        CodecPluginDef definition;
        definition.name      = "FDKAACDecoderPlugin";
        definition.codecType = CodecType::AUDIO_DECODER;
        definition.rank      = RANK_MAX;
        definition.creator   = FDKAACDecoderCreator, UpdatePluginDefinition(definition);
        if (reg->AddPlugin(definition) != Status::OK) {
            MEDIA_LOG_W("register minimp4 aac decoder plugin failed");
        }
        return Status::OK;
    }

    void UpdatePluginDefinition(CodecPluginDef& definition)
    {
        Capability cap("audio/unknown");
        cap.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_AAC);

        MEDIA_LOG_W("UpdatePluginDefinition\n");
        DiscreteCapability<uint32_t> values {96000, 88200, 64000, 48000, 44100, 32000, 24000, 
        22050, 16000, 12000, 11025, 8000, 7350};
        cap.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_RATE, values);


        DiscreteCapability<AudioChannelLayout> channelLayoutValues {AudioChannelLayout::MONO, AudioChannelLayout::STEREO};
        cap.AppendDiscreteKeys<AudioChannelLayout>(Capability::Key::AUDIO_CHANNEL_LAYOUT, channelLayoutValues);

        DiscreteCapability<AudioSampleFormat> sampleFmtValues {AudioSampleFormat::S16, AudioSampleFormat::F32P, AudioSampleFormat::S16P};
        cap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, sampleFmtValues);

        DiscreteCapability<AudioAacProfile> aacProfileValues {AudioAacProfile::LC};
        cap.AppendDiscreteKeys<AudioAacProfile>(Capability::Key::AUDIO_AAC_PROFILE, aacProfileValues);

        DiscreteCapability<AudioAacStreamFormat> aacStreamFmtValues {AudioAacStreamFormat::MP4ADTS};
        cap.AppendDiscreteKeys<AudioAacStreamFormat>(Capability::Key::AUDIO_AAC_STREAM_FORMAT, aacStreamFmtValues);

        definition.inCaps.push_back(cap);
        definition.outCaps.emplace_back(Capability(OHOS::Media::MEDIA_MIME_AUDIO_RAW));
    }

    void UnRegisterAudioDecoderPlugin()
    {
        return;
    }
}

PLUGIN_DEFINITION(FDKAACDecoder, LicenseType::LGPL, RegisterDecoderPlugin, [] {});

namespace OHOS {
namespace Media {
namespace Plugin {

constexpr uint32_t AAC_DECODER_SAMPLE_SIZE = sizeof(signed short);
constexpr uint32_t PCM_SIZE = 2048 * AAC_DECODER_SAMPLE_SIZE;
constexpr uint32_t FRAME_MAX_COUNT = 16 * 1024;

FDKAACDecoderPlugin::FDKAACDecoderPlugin(std::string name)
    : CodecPlugin(std::move(name)),
      fdkAAC_{nullptr},
      audioParameter_{ { Tag::REQUIRED_OUT_BUFFER_CNT, (uint32_t)BUFFER_ITEM_CNT } },
      inBuffer_ {nullptr},
      outBuffer_ {nullptr}
{
    MEDIA_LOG_I("FDKAACDecoderPlugin, plugin name: %s", pluginName_.c_str());
}

FDKAACDecoderPlugin::~FDKAACDecoderPlugin()
{
    MEDIA_LOG_I("~FDKAACDecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Status FDKAACDecoderPlugin::Init()
{
    return Status::OK;
}

Status FDKAACDecoderPlugin::Deinit()
{
    Reset();
    return Status::OK;
}

Status FDKAACDecoderPlugin::SetParameter(Tag tag, const ValueType& value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    audioParameter_.insert(std::make_pair(tag, value));
    return Status::OK;
}

Status FDKAACDecoderPlugin::GetParameter(Tag tag, ValueType& value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    auto item = audioParameter_.find(tag);
    if (item != audioParameter_.end()) {
        value = item->second;
        return Status::OK;
    }
    return Status::ERROR_INVALID_PARAMETER;
}

Status FDKAACDecoderPlugin::Prepare()
{
    Status ret;
    {
        OSAL::ScopedLock lock(avMutex_);
        ret = AudioDecoderAACMp4Open();
    }
    return ret;
}

Status FDKAACDecoderPlugin::Reset()
{
    {
        OSAL::ScopedLock lock(avMutex_);
        OSAL::ScopedLock lock1(parameterMutex_);
        AudioDecoderAACMp4Close();
        audioParameter_.clear();
        if (outBuffer_) {
            outBuffer_.reset();
            outBuffer_ = nullptr;
        }
    }
    return Status::OK;
}

Status FDKAACDecoderPlugin::Start()
{
    {
        OSAL::ScopedLock lock(avMutex_);
        if (fdkAAC_ == nullptr) {
            return Status::ERROR_WRONG_STATE;
        }
    }
    return Status::OK;
}

Status FDKAACDecoderPlugin::Stop()
{
    OSAL::ScopedLock lock(avMutex_);
    AudioDecoderAACMp4Close();
    if (outBuffer_) {
        outBuffer_.reset();
        outBuffer_ = nullptr;
    }
    return Status::OK;
}

bool FDKAACDecoderPlugin::IsParameterSupported(Tag tag) 
{
    if (tag == Tag::REQUIRED_OUT_BUFFER_CNT) {
        return true;
    }
    return false;
}

std::shared_ptr<Allocator> FDKAACDecoderPlugin::GetAllocator()
{
    return nullptr;
}

Status FDKAACDecoderPlugin::SetCallback(const std::shared_ptr<Callback> &cb)
{
    return Status::OK;
}

Status FDKAACDecoderPlugin::SetDataCallback(const std::weak_ptr<DataCallback> &dataCallback)
{
    return Status::OK;
}

Status FDKAACDecoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer> &inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue input buffer");
    if (inBuffer_ != nullptr) {
        return Status::ERROR_TIMED_OUT;
    }
    (void)timeoutMs;
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("decoder does not support fd buffer");
        return Status::ERROR_INVALID_DATA;
    }
    inBuffer_ = inputBuffer;
    return Status::OK;
}

Status FDKAACDecoderPlugin::DequeueInputBuffer(std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("DequeueInputBuffer");
    (void)timeoutMs;
    return Status::OK;
}

Status FDKAACDecoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue out put");
    (void)timeoutMs;
    if (outBuffer_ != nullptr) {
        return Status::ERROR_TIMED_OUT;
    }
    if (!outputBuffers) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    outBuffer_ = outputBuffers;
    return Status::OK;
}

Status FDKAACDecoderPlugin::DequeueOutputBuffer(std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
{
    MEDIA_LOG_D("DequeueOutputBuffer");
    (void)timeoutMs;
    Status status;
    status = ReceiveBuffer();
    inBuffer_.reset();
    inBuffer_ = nullptr;
    if (status == Status::OK || status == Status::END_OF_STREAM) {
        outputBuffers = outBuffer_;
    }
    outBuffer_.reset();
    outBuffer_ = nullptr;
    return status;
}

Status FDKAACDecoderPlugin::ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo)
{
    Status status;
    if (inBuffer_->IsEmpty() && (inBuffer_->flag & BUFFER_FLAG_EOS) != 0) {
        ioInfo->GetMemory()->Reset();
        ioInfo->flag = BUFFER_FLAG_EOS;
        status = Status::END_OF_STREAM;
    } else {
        status = AudioDecoderAACMp4Process(inBuffer_, ioInfo);
    }
    return status;
}

Status FDKAACDecoderPlugin::ReceiveBuffer()
{
    if (inBuffer_ == nullptr) {
        return Status::ERROR_NOT_ENOUGH_DATA;
    }
    std::shared_ptr<Buffer> ioInfo = outBuffer_;
    if ((ioInfo == nullptr) || ioInfo->IsEmpty() || (ioInfo->GetBufferMeta()->GetType() != BufferMetaType::AUDIO)) {
        MEDIA_LOG_W("no buffer");
        return Status::ERROR_NO_MEMORY;
    }
    Status status;
    {
        OSAL::ScopedLock lock(avMutex_);
        status = ReceiveBufferLocked(ioInfo);
    }
    return status;
}

Status FDKAACDecoderPlugin::Flush()
{
    OSAL::ScopedLock lock(avMutex_);
    outBuffer_.reset();
    outBuffer_ = nullptr;
    return Status::OK;
}

Status FDKAACDecoderPlugin::AudioDecoderAACMp4Open()
{
    fdkAAC_ = aacDecoder_Open(TT_MP4_ADTS,1);
    return fdkAAC_ == nullptr ? Status::ERROR_UNKNOWN : Status::OK;
}

void FDKAACDecoderPlugin::AudioDecoderAACMp4Close()
{
    if (fdkAAC_ != nullptr) {
        aacDecoder_Close(fdkAAC_);
    }
}

Status FDKAACDecoderPlugin::AudioDecoderAACMp4Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer)
{
    if (inBuffer == nullptr || outBuffer == nullptr) {
        return Status::ERROR_UNKNOWN;
    }
    auto inData  = inBuffer->GetMemory();
    auto outData = outBuffer->GetMemory();
    const uint8_t *FramePtr = inData->GetReadOnlyData();
    size_t inputLength = inData->GetSize();
    uint32_t remain_size = inputLength;
    AAC_DECODER_ERROR err;

    err = aacDecoder_Fill(fdkAAC_,  const_cast<unsigned char**>(&FramePtr), &inputLength, &remain_size);
    if (AAC_DEC_OK != err || remain_size != 0) {
        MEDIA_LOG_E("aacDecoder_Fill error is %d remain =%d",err,remain_size);
        return Status::ERROR_UNKNOWN;
    }

    signed short *cachedFrame = static_cast<signed short *>(malloc(PCM_SIZE));
    if (cachedFrame == nullptr) {
        return Status::ERROR_NO_MEMORY;
    }
    (void)memset_s(cachedFrame, sizeof(PCM_SIZE), 0, sizeof(PCM_SIZE));

    err = aacDecoder_DecodeFrame(fdkAAC_, cachedFrame, PCM_SIZE / 2, 0);
    if (AAC_DEC_OK != err) {
        MEDIA_LOG_E("aacDecoder_DecodeFrame error is %d",err);
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }

    CStreamInfo *streamInfo { nullptr };
    streamInfo = aacDecoder_GetStreamInfo(fdkAAC_);
    if (streamInfo == nullptr) {
        MEDIA_LOG_E("aacDecoder_GetStreamInfo failed");
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }

    if (streamInfo->frameSize == 0 || streamInfo->frameSize >= FRAME_MAX_COUNT) {
        MEDIA_LOG_E("streamInfo is invalid");
        free(cachedFrame);
        return Status::ERROR_INVALID_PARAMETER;
    }

    uint32_t packet_length = static_cast<uint32_t>(streamInfo->frameSize) * static_cast<uint32_t>(streamInfo->numChannels) * AAC_DECODER_SAMPLE_SIZE;
    uint8_t *tempPtr = static_cast<uint8_t *>(malloc(packet_length));
    if (tempPtr == nullptr) {
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }
    (void)memset_s(tempPtr, packet_length, 0, packet_length);
    memcpy_s(tempPtr, packet_length, cachedFrame, packet_length);
    if ((outData->GetCapacity() >= packet_length) && (packet_length <= PCM_SIZE)) {
        outData->Write(tempPtr, packet_length);
        MEDIA_LOG_D("packet_length = %d", packet_length);
        free(cachedFrame);
        free(tempPtr);
        return Status::OK;
    } else {
        MEDIA_LOG_E("not enough buffer memory");
        free(cachedFrame);
        free(tempPtr);
        return Status::ERROR_NO_MEMORY;
    }
}

} // namespace Plugin
} // namespace Media
} // namespace OHOS   