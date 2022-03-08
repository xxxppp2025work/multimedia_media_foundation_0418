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

#define HST_LOG_TAG "WavDecoderPlugin"

#include "wav_decoder_plugin.h"
#include <cstring>
#include <map>
#include <set>
#include "utils/constants.h"

#include "plugin/common/plugin_audio_tags.h"
#include "plugin/common/plugin_buffer.h"
#include "plugin/interface/codec_plugin.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace WavPlugin {
namespace {
    constexpr uint32_t WAV_PCM_LENGTH = 4096;
    constexpr uint32_t MAX_RANK       = 100;
}

WavDecoderPlugin::WavDecoderPlugin(std::string name)
    : CodecPlugin(std::move(name)),
      samplesPerFrame_(0),
      channels_(0)
{
    MEDIA_LOG_I("WavDecoderPlugin, plugin name: " PUBLIC_LOG_S, pluginName_.c_str());
}

WavDecoderPlugin::~WavDecoderPlugin()
{
    MEDIA_LOG_I("~WavDecoderPlugin, plugin name: " PUBLIC_LOG_S, pluginName_.c_str());
}

Status WavDecoderPlugin::Init()
{
    return Status::OK;
}

Status WavDecoderPlugin::Deinit()
{
    return Status::OK;
}

Status WavDecoderPlugin::SetParameter(Tag tag, const ValueType& value)
{
    return Status::OK;
}

Status WavDecoderPlugin::GetParameter(Tag tag, ValueType& value)
{
    return Status::ERROR_INVALID_PARAMETER;
}

Status WavDecoderPlugin::Prepare()
{
    return Status::OK;
}

Status WavDecoderPlugin::Reset()
{
    return Status::OK;
}

Status WavDecoderPlugin::Start()
{
    return Status::OK;
}

Status WavDecoderPlugin::Stop()
{
    return Status::OK;
}

std::shared_ptr<Allocator> WavDecoderPlugin::GetAllocator()
{
    return nullptr;
}

Status WavDecoderPlugin::SetCallback(Callback* cb)
{
    return Status::OK;
}

Status WavDecoderPlugin::GetPcmDataProcess(const std::shared_ptr<Buffer>& inputBuffer,
    std::shared_ptr<Buffer>& outputBuffer)
{
    if (inputBuffer == nullptr) {
        return Status::ERROR_NOT_ENOUGH_DATA;
    }
    if (inputBuffer->IsEmpty() && (inputBuffer->flag & BUFFER_FLAG_EOS) != 0) {
        MEDIA_LOG_I("eos received");
        outputBuffer->GetMemory()->Reset();
        outputBuffer->flag |= BUFFER_FLAG_EOS;
        return Status::END_OF_STREAM;
    } else if (outputBuffer == nullptr || outputBuffer->IsEmpty()) {
        MEDIA_LOG_W("outputBuffer nullptr warning");
        return Status::ERROR_INVALID_PARAMETER;
    }

    return AudioDecoderWavProcess(inputBuffer_, outputBuffer);
}

Status WavDecoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue output buffer");
    (void)timeoutMs;
    if (!outputBuffers) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    outputBuffer_ = outputBuffers;
    return SendOutputBuffer();
}

Status WavDecoderPlugin::SendOutputBuffer()
{
    MEDIA_LOG_D("send output buffer");
    OSAL::ScopedLock lock(ioMutex_);
    Status status = GetPcmDataProcess(inputBuffer_, outputBuffer_);
    inputBuffer_.reset();
    inputBuffer_ = nullptr;
    if (status == Status::OK || status == Status::END_OF_STREAM) {
        dataCb_->OnOutputBufferDone(outputBuffer_);
    }
    outputBuffer_.reset();
    outputBuffer_ = nullptr;
    return status;
}

Status WavDecoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue input buffer");
    (void)timeoutMs;
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("decoder does not support fd buffer");
        return Status::ERROR_INVALID_DATA;
    } else {
        inputBuffer_ = inputBuffer;
        return Status::OK;
    }
}

Status WavDecoderPlugin::Flush()
{
    return Status::OK;
}

Status WavDecoderPlugin::SetDataCallback(DataCallback* dataCallback)
{
    dataCb_ = dataCallback;
    return Status::OK;
}

Status WavDecoderPlugin::AudioDecoderWavProcess(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer)
{
    if (inBuffer == nullptr || outBuffer == nullptr) {
        return Status::ERROR_UNKNOWN;
    }
    auto inData  = inBuffer->GetMemory();
    auto outData = outBuffer->GetMemory();
    outData->Write(inData->GetReadOnlyData(), inData->GetSize());
    MEDIA_LOG_I("AudioDecoderWavProcess in");
    return Status::OK;
}

namespace {
void UpdatePluginDefinition(CodecPluginDef& definition);
std::shared_ptr<CodecPlugin> WavDecoderCreator(const std::string& name)
{
    return std::make_shared<WavDecoderPlugin>(name);
}

Status RegisterDecoderPlugin(const std::shared_ptr<Register>& reg)
{
    MEDIA_LOG_I("RegisterPlugins called.");
    if (!reg) {
        MEDIA_LOG_E("RegisterPlugins failed due to nullptr pointer for reg.");
        return Status::ERROR_INVALID_PARAMETER;
    }

    CodecPluginDef definition;
    definition.name      = "WavDecoderPlugin";
    definition.codecType = CodecType::AUDIO_DECODER;
    definition.rank      = MAX_RANK;
    definition.creator   = WavDecoderCreator;
    UpdatePluginDefinition(definition);
    if (reg->AddPlugin(definition) != Status::OK) {
        MEDIA_LOG_W("register wav decoder plugin failed");
    }
    return Status::OK;
}

void UpdatePluginDefinition(CodecPluginDef& definition)
{
    Capability cap("audio/unknown");
    cap.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_WAV);

    DiscreteCapability<uint32_t> values = {8000, 16000, 22050, 44100, 48000, 32000}; // 8000, 16000 etc. sample rates
    cap.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_RATE, values);

    DiscreteCapability<AudioChannelLayout> channelLayoutValues = {
            AudioChannelLayout::MONO, AudioChannelLayout::STEREO};
    cap.AppendDiscreteKeys<AudioChannelLayout>(Capability::Key::AUDIO_CHANNEL_LAYOUT, channelLayoutValues);

    definition.inCaps.push_back(cap);

    Capability outCap(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    outCap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, {AudioSampleFormat::S16});
    definition.outCaps.emplace_back(outCap);
}
}

PLUGIN_DEFINITION(WavDecoder, LicenseType::APACHE_V2, RegisterDecoderPlugin, [] {});
} // namespace WavPlugin
} // namespace Plugin
} // namespace Media
} // namespace OHOS