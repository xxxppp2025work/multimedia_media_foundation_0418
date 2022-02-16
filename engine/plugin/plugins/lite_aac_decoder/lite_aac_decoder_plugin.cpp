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

#define HST_LOG_TAG "LiteAACDecoderPlugin"

#include "lite_aac_decoder_plugin.h"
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
    constexpr unsigned int BUFFER_ITEM_CNT = 6;

    std::shared_ptr<CodecPlugin> LiteAACDecoderCreator(const std::string& name)
    {
        return std::make_shared<LiteAACDecoderPlugin>(name);
    }

    Status RegisterDecoderPlugin(const std::shared_ptr<Register>& reg)
    {
        MEDIA_LOG_D("RegisterDecoderPlugin called.");
        if (!reg) {
            MEDIA_LOG_E("RegisterDecoderPlugin failed due to null pointer for reg.");
            return Status::ERROR_INVALID_PARAMETER;
        }

        CodecPluginDef definition;
        definition.name      = "LiteAACDecoderPlugin";
        definition.codecType = CodecType::AUDIO_DECODER;
        definition.rank      = RANK_MAX;
        definition.creator   = LiteAACDecoderCreator;
        UpdatePluginDefinition(definition);
        if (reg->AddPlugin(definition) != Status::OK) {
            MEDIA_LOG_W("register lite aac decoder plugin failed");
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

        DiscreteCapability<AudioSampleFormat> sampleFmtValues {AudioSampleFormat::S16};
        cap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, sampleFmtValues);

        DiscreteCapability<AudioAacProfile> aacProfileValues {AudioAacProfile::LC};
        cap.AppendDiscreteKeys<AudioAacProfile>(Capability::Key::AUDIO_AAC_PROFILE, aacProfileValues);

        DiscreteCapability<AudioAacStreamFormat> aacStreamFmtValues {AudioAacStreamFormat::MP4ADTS};
        cap.AppendDiscreteKeys<AudioAacStreamFormat>(Capability::Key::AUDIO_AAC_STREAM_FORMAT, aacStreamFmtValues);

        definition.inCaps.push_back(cap);
        Capability outCap(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
        outCap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, {AudioSampleFormat::S16});
        definition.outCaps.emplace_back(outCap);
    }

    void UnRegisterAudioDecoderPlugin()
    {
        return;
    }
}


PLUGIN_DEFINITION(LiteAACDecoder, LicenseType::LGPL, RegisterDecoderPlugin, [] {});

namespace OHOS {
namespace Media {
namespace Plugin {
constexpr unsigned int AAC_DECODER_SAMPLE_SIZE = sizeof(signed short);
constexpr unsigned int PCM_SIZE = 2048 * AAC_DECODER_SAMPLE_SIZE;
constexpr unsigned int FRAME_MAX_COUNT = 16 * 1024;

LiteAACDecoderPlugin::LiteAACDecoderPlugin(std::string name)
    : CodecPlugin(std::move(name)),
      audioParameter_{ { Tag::REQUIRED_OUT_BUFFER_CNT, (unsigned int)BUFFER_ITEM_CNT } },
      inBuffer_ {nullptr},
      outBuffer_ {nullptr}
{
    MEDIA_LOG_I("LiteAACDecoderPlugin, plugin name: %s", pluginName_.c_str());
}

LiteAACDecoderPlugin::~LiteAACDecoderPlugin()
{
    MEDIA_LOG_I("~LiteAACDecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Status LiteAACDecoderPlugin::Init()
{
    return Status::OK;
}

Status LiteAACDecoderPlugin::Deinit()
{
    Reset();
    return Status::OK;
}

Status LiteAACDecoderPlugin::SetParameter(Tag tag, const ValueType& value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    audioParameter_.insert(std::make_pair(tag, value));
    return Status::OK;
}

Status LiteAACDecoderPlugin::GetParameter(Tag tag, ValueType& value)
{
    OSAL::ScopedLock lock(parameterMutex_);
    auto item = audioParameter_.find(tag);
    if (item != audioParameter_.end()) {
        value = item->second;
        return Status::OK;
    }
    return Status::ERROR_INVALID_PARAMETER;
}

Status LiteAACDecoderPlugin::Prepare()
{
    OSAL::ScopedLock lock(avMutex_);
    Status ret = AudioDecoderAACMp4Open();
    return ret;
}

Status LiteAACDecoderPlugin::Reset()
{
    OSAL::ScopedLock lock(avMutex_);
    OSAL::ScopedLock lock1(parameterMutex_);
    AudioDecoderAACMp4Close();
    audioParameter_.clear();
    if (outBuffer_) {
        outBuffer_.reset();
        outBuffer_ = nullptr;
    }
    return Status::OK;
}

Status LiteAACDecoderPlugin::Start()
{
    return Status::OK;
}

Status LiteAACDecoderPlugin::Stop()
{
    OSAL::ScopedLock lock(avMutex_);
    AudioDecoderAACMp4Close();
    if (outBuffer_) {
        outBuffer_.reset();
        outBuffer_ = nullptr;
    }
    return Status::OK;
}

bool LiteAACDecoderPlugin::IsParameterSupported(Tag tag) 
{
    if (tag == Tag::REQUIRED_OUT_BUFFER_CNT) {
        return true;
    }
    return false;
}

std::shared_ptr<Allocator> LiteAACDecoderPlugin::GetAllocator()
{
    return nullptr;
}

Status LiteAACDecoderPlugin::SetCallback(Callback* cb)
{
    return Status::OK;
}

Status LiteAACDecoderPlugin::SetDataCallback(const std::weak_ptr<DataCallback> &dataCallback)
{
    return Status::OK;
}

Status LiteAACDecoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer> &inputBuffer, int32_t timeoutMs)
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

Status LiteAACDecoderPlugin::DequeueInputBuffer(std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("DequeueInputBuffer");
    (void)timeoutMs;
    return Status::OK;
}

Status LiteAACDecoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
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

Status LiteAACDecoderPlugin::DequeueOutputBuffer(std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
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

Status LiteAACDecoderPlugin::ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo)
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

Status LiteAACDecoderPlugin::ReceiveBuffer()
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

Status LiteAACDecoderPlugin::Flush()
{
    OSAL::ScopedLock lock(avMutex_);
    outBuffer_.reset();
    outBuffer_ = nullptr;
    return Status::OK;
}

Status LiteAACDecoderPlugin::AudioDecoderAACMp4Open()
{
    int ret = aac_decoder_init();
    return ret == -1 ? Status::ERROR_UNKNOWN : Status::OK;
}

void LiteAACDecoderPlugin::AudioDecoderAACMp4Close()
{
    aac_decoder_close();
}

Status LiteAACDecoderPlugin::AudioDecoderAACMp4Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer)
{
    if (inBuffer == nullptr || outBuffer == nullptr) {
        return Status::ERROR_UNKNOWN;
    }
    auto inData  = inBuffer->GetMemory();
    auto outData = outBuffer->GetMemory();
    const uint8_t *FramePtr = inData->GetReadOnlyData();
    size_t inputLength = inData->GetSize();
    unsigned int remain_size = inputLength;
    int err;

    err = aac_decoder_input_data(const_cast<unsigned char**>(&FramePtr), static_cast<size_t *>(&inputLength), &remain_size);
    if (0 != err) {
        MEDIA_LOG_E("aac_decoder_input_data error is %d",err);
        return Status::ERROR_UNKNOWN;
    }

    signed short *cachedFrame = static_cast<signed short *>(malloc(PCM_SIZE));
    if (cachedFrame == nullptr) {
        return Status::ERROR_NO_MEMORY;
    }
    (void)memset_s(cachedFrame, sizeof(PCM_SIZE), 0, sizeof(PCM_SIZE));

    err = aac_decoder_get_frame(cachedFrame, PCM_SIZE / 2, 0);
    if (0 != err) {
        MEDIA_LOG_E("aac_decoder_get_frame error is %d remain_size %d",err, remain_size);
        for (int i = 0; i < inputLength; i++) {
            MEDIA_LOG_E("FramePtr[%d] 0x%x", i, FramePtr[i]);
        }
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }

    aac_stream_info_t  *aacInfo_;
    aacInfo_ = aac_decoder_get_meida_info();
    if (aacInfo_ == NULL) {
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }

    if (aacInfo_->frame_size == 0 || aacInfo_->frame_size >= FRAME_MAX_COUNT) {
        MEDIA_LOG_E("aacInfo_ is invalid");
        free(cachedFrame);
        return Status::ERROR_INVALID_PARAMETER;
    }

    unsigned int packet_length = static_cast<unsigned int>(aacInfo_->frame_size) * static_cast<unsigned int>(aacInfo_->channel_num) * AAC_DECODER_SAMPLE_SIZE;
    uint8_t *tempPtr = static_cast<uint8_t *>(malloc(packet_length));
    if (tempPtr == nullptr) {
        free(cachedFrame);
        return Status::ERROR_UNKNOWN;
    }
    (void)memset_s(tempPtr, packet_length, 0, packet_length);
    memcpy_s(tempPtr, packet_length, cachedFrame, packet_length);
    if ((outData->GetCapacity() >= packet_length) && (packet_length <= PCM_SIZE)) {
        outData->Write(tempPtr, packet_length);
        MEDIA_LOG_D("packet_length %d", packet_length);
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