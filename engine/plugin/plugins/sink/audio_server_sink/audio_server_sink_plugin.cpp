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

#define HST_LOG_TAG "AudioServerSinkPlugin"

#include "audio_server_sink_plugin.h"
#include <functional>
#include "audio_errors.h"
#include "foundation/log.h"
#include "utils/constants.h"

namespace {
using namespace OHOS::Media::Plugin;

constexpr uint64_t TIME_MS_TO_NS = 1000000;

const std::pair<OHOS::AudioStandard::AudioSamplingRate, uint32_t> g_auSampleRateMap[] = {
    {OHOS::AudioStandard::SAMPLE_RATE_8000, 8000},
    {OHOS::AudioStandard::SAMPLE_RATE_11025, 11025},
    {OHOS::AudioStandard::SAMPLE_RATE_12000, 12000},
    {OHOS::AudioStandard::SAMPLE_RATE_16000, 16000},
    {OHOS::AudioStandard::SAMPLE_RATE_22050, 22050},
    {OHOS::AudioStandard::SAMPLE_RATE_24000, 24000},
    {OHOS::AudioStandard::SAMPLE_RATE_32000, 32000},
    {OHOS::AudioStandard::SAMPLE_RATE_44100, 44100},
    {OHOS::AudioStandard::SAMPLE_RATE_48000, 48000},
    {OHOS::AudioStandard::SAMPLE_RATE_64000, 64000},
    {OHOS::AudioStandard::SAMPLE_RATE_96000, 96000},
};

const std::pair<OHOS::AudioStandard::AudioSampleFormat, AudioSampleFormat> g_aduFmtMap[] = {
    {OHOS::AudioStandard::SAMPLE_U8, AudioSampleFormat::U8},
    {OHOS::AudioStandard::SAMPLE_S16LE, AudioSampleFormat::S16},
    {OHOS::AudioStandard::SAMPLE_S24LE, AudioSampleFormat::S24},
    {OHOS::AudioStandard::SAMPLE_S32LE, AudioSampleFormat::S32}
};

const std::pair<OHOS::AudioStandard::AudioChannel, uint32_t> g_auChannelsMap[] = {
    {OHOS::AudioStandard::MONO, 1},
    {OHOS::AudioStandard::STEREO, 2},
};

std::map<AVSampleFormat, AudioSampleFormat> g_formatMap = {
     {AV_SAMPLE_FMT_U8, AudioSampleFormat::U8},   {AV_SAMPLE_FMT_U8P, AudioSampleFormat::U8P},
     {AV_SAMPLE_FMT_S16, AudioSampleFormat::S16}, {AV_SAMPLE_FMT_S16P, AudioSampleFormat::S16P},
     {AV_SAMPLE_FMT_S32, AudioSampleFormat::S32}, {AV_SAMPLE_FMT_S32P, AudioSampleFormat::S32P},
     {AV_SAMPLE_FMT_FLT, AudioSampleFormat::F32}, {AV_SAMPLE_FMT_FLTP, AudioSampleFormat::F32P},
     {AV_SAMPLE_FMT_DBL, AudioSampleFormat::F64}, {AV_SAMPLE_FMT_DBLP, AudioSampleFormat::F64P},
};

std::map<AudioSampleFormat, AVSampleFormat> g_reverseFormatMap = {
      {AudioSampleFormat::U8, AV_SAMPLE_FMT_U8},   {AudioSampleFormat::U8P, AV_SAMPLE_FMT_U8P},
      {AudioSampleFormat::S16, AV_SAMPLE_FMT_S16}, {AudioSampleFormat::S16P, AV_SAMPLE_FMT_S16P},
      {AudioSampleFormat::S32, AV_SAMPLE_FMT_S32}, {AudioSampleFormat::S32P, AV_SAMPLE_FMT_S32P},
      {AudioSampleFormat::F32, AV_SAMPLE_FMT_FLT}, {AudioSampleFormat::F32P, AV_SAMPLE_FMT_FLTP},
      {AudioSampleFormat::F64, AV_SAMPLE_FMT_DBL}, {AudioSampleFormat::F64P, AV_SAMPLE_FMT_DBLP},
};

bool SampleRateEnum2Num(OHOS::AudioStandard::AudioSamplingRate enumVal, uint32_t& numVal)
{
    for (const auto& item : g_auSampleRateMap) {
        if (item.first == enumVal) {
            numVal = item.second;
            return true;
        }
    }
    numVal = 0;
    return false;
}

bool SampleRateNum2Enum (uint32_t numVal, OHOS::AudioStandard::AudioSamplingRate& enumVal)
{
    for (const auto& item : g_auSampleRateMap) {
        if (item.second == numVal) {
            enumVal = item.first;
            return true;
        }
    }
    return false;
}

bool ChannelNumEnum2Num(OHOS::AudioStandard::AudioChannel enumVal, uint32_t& numVal)
{
    for (const auto& item : g_auChannelsMap) {
        if (item.first == enumVal) {
            numVal = item.second;
            return true;
        }
    }
    return false;
}

bool ChannelNumNum2Enum(uint32_t numVal, OHOS::AudioStandard::AudioChannel& enumVal)
{
    for (const auto& item : g_auChannelsMap) {
        if (item.second == numVal) {
            enumVal = item.first;
            return true;
        }
    }
    return false;
}

bool StdSampleFmt2PluginFmt(OHOS::AudioStandard::AudioSampleFormat aFmt, AudioSampleFormat& pFmt)
{
    for (const auto& item : g_aduFmtMap) {
        if (item.first == aFmt) {
            pFmt = item.second;
            return true;
        }
    }
    return false;
}

bool PluginFmt2SampleFmt(AudioSampleFormat pFmt, OHOS::AudioStandard::AudioSampleFormat& aFmt)
{
    for (const auto& item : g_aduFmtMap) {
        if (item.second == pFmt) {
            aFmt = item.first;
            return true;
        }
    }
    return false;
}

std::shared_ptr<AudioSinkPlugin> AudioServerSinkPluginCreater(const std::string& name)
{
    return std::make_shared<OHOS::Media::AuSrSinkPlugin::AudioServerSinkPlugin>(name);
}

void UpdateSupportedSampleRate(Capability& inCaps)
{
    auto supportedSampleRateList = OHOS::AudioStandard::AudioRenderer::GetSupportedSamplingRates();
    if (!supportedSampleRateList.empty()) {
        DiscreteCapability<uint32_t> values;
        for (const auto& rate : supportedSampleRateList) {
            uint32_t sampleRate = 0;
            if (SampleRateEnum2Num(rate, sampleRate)) {
                values.push_back(sampleRate);
            }
        }
        if (!values.empty()) {
            inCaps.AppendDiscreteKeys<uint32_t>(Capability::Key::AUDIO_SAMPLE_RATE, values);
        }
    }
}

void UpdateSupportedChannels(Capability& inCaps)
{
    auto supportedChannelsList = OHOS::AudioStandard::AudioRenderer::GetSupportedChannels();
    if (!supportedChannelsList.empty()) {
        DiscreteCapability<uint32_t> values;
        for (const auto& channel : supportedChannelsList) {
            uint32_t channelNum = 0;
            if (ChannelNumEnum2Num(channel, channelNum)) {
                values.push_back(channelNum);
            }
        }
        if (!values.empty()) {
            inCaps.AppendDiscreteKeys<uint32_t>(Capability::Key::AUDIO_CHANNELS, values);
        }
    }
}

void UpdateSupportedSampleFormat(Capability& inCaps)
{
    DiscreteCapability<AudioSampleFormat> values;
    values.emplace_back(AudioSampleFormat::S8);
    values.emplace_back(AudioSampleFormat::U8);
    values.emplace_back(AudioSampleFormat::S8P);
    values.emplace_back(AudioSampleFormat::U8P);

    values.emplace_back(AudioSampleFormat::S16);
    values.emplace_back(AudioSampleFormat::U16);
    values.emplace_back(AudioSampleFormat::S16P);
    values.emplace_back(AudioSampleFormat::U16P);

    values.emplace_back(AudioSampleFormat::S24);
    values.emplace_back(AudioSampleFormat::U24);
    values.emplace_back(AudioSampleFormat::S24P);
    values.emplace_back(AudioSampleFormat::U24P);

    values.emplace_back(AudioSampleFormat::S32);
    values.emplace_back(AudioSampleFormat::U32);
    values.emplace_back(AudioSampleFormat::S32P);
    values.emplace_back(AudioSampleFormat::U32P);

    values.emplace_back(AudioSampleFormat::S64);
    values.emplace_back(AudioSampleFormat::U64);
    values.emplace_back(AudioSampleFormat::S64P);
    values.emplace_back(AudioSampleFormat::U64P);

    values.emplace_back(AudioSampleFormat::F32);
    values.emplace_back(AudioSampleFormat::F32P);
    values.emplace_back(AudioSampleFormat::F64);
    values.emplace_back(AudioSampleFormat::F64P);

    inCaps.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, values);
}

Status AudioServerSinkRegister(const std::shared_ptr<Register>& reg)
{
    AudioSinkPluginDef definition;
    definition.name = "AudioServerSink";
    definition.description = "Audio sink for audio server of media standard";
    definition.rank = 100; // 100: max rank
    definition.creator = AudioServerSinkPluginCreater;
    Capability inCaps(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    UpdateSupportedSampleRate(inCaps);
    UpdateSupportedChannels(inCaps);
    UpdateSupportedSampleFormat(inCaps);
    definition.inCaps.push_back(inCaps);
    return reg->AddPlugin(definition);
}

PLUGIN_DEFINITION(AudioServerSink, LicenseType::APACHE_V2, AudioServerSinkRegister, [] {});
} // namespace

namespace OHOS {
namespace Media {
namespace AuSrSinkPlugin {
using namespace OHOS::Media::Plugin;

AudioServerSinkPlugin::AudioServerSinkPlugin(std::string name)
    : Plugin::AudioSinkPlugin(std::move(name)), audioRenderer_(nullptr)
{
}

AudioServerSinkPlugin::~AudioServerSinkPlugin()
{
    MEDIA_LOG_I("~AudioServerSinkPlugin() entered.");
    (void)Deinit();
}

Status AudioServerSinkPlugin::Init()
{
    MEDIA_LOG_I("Init entered.");
    if (audioRenderer_ == nullptr) {
        audioRenderer_ = AudioStandard::AudioRenderer::Create(AudioStandard::AudioStreamType::STREAM_MUSIC);
        if (audioRenderer_ == nullptr) {
            MEDIA_LOG_E("Create audioRenderer_ fail");
            return Status::ERROR_UNKNOWN;
        }
    }
    return Status::OK;
}

Status AudioServerSinkPlugin::Deinit()
{
    MEDIA_LOG_I("Deinit entered.");
    if (audioRenderer_ != nullptr) {
        if (audioRenderer_->Release()) {
            MEDIA_LOG_I("audioRenderer_ released");
        } else {
            MEDIA_LOG_E("Release audioRenderer_ fail");
        }
        audioRenderer_ = nullptr;
        return Status::OK;
    }
    return Status::ERROR_UNKNOWN;
}

Status AudioServerSinkPlugin::Prepare()
{
    MEDIA_LOG_I("Prepare entered.");
    AudioStandard::AudioRendererParams params;
    auto supportedEncodingTypes = AudioStandard::AudioRenderer::GetSupportedEncodingTypes();
    for (auto& supportedEncodingType : supportedEncodingTypes) {
        if (supportedEncodingType == AudioStandard::ENCODING_PCM) {
            params.encodingType = AudioStandard::ENCODING_PCM;
            break;
        }
    }
    if (params.encodingType != AudioStandard::ENCODING_PCM) {
        MEDIA_LOG_E("audioRenderer_ do not support pcm encoding");
        return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status AudioServerSinkPlugin::Reset()
{
    MEDIA_LOG_I("Reset entered.");
    if (audioRenderer_->GetStatus() == AudioStandard::RendererState::RENDERER_RUNNING) {
        if (!audioRenderer_->Stop()) {
            MEDIA_LOG_E("Stop audioRenderer_ fail");
            return Status::ERROR_UNKNOWN;
        }
        MEDIA_LOG_I("Stop audioRenderer_ success");
    }
    bitRate_ = 0;

    needReformat_ = false;
    srcFfmpegFmt_ = AVSampleFormat::AV_SAMPLE_FMT_NONE;
    srcFrameSize_ = 0;
    srcBytesPerSample_ = 0;
    resampleCache_.clear();
    resampleChannelAddr_.clear();
    return Status::OK;
}

bool AudioServerSinkPlugin::CheckReformat()
{
    auto supportedFormatsList = OHOS::AudioStandard::AudioRenderer::GetSupportedFormats();
    if (!supportedFormatsList.empty()) {
        for (const auto& fmt : supportedFormatsList) {
            auto pFmt = AudioSampleFormat::U8;
            if (StdSampleFmt2PluginFmt(fmt, pFmt)) {
                if (pFmt == srcPluginFmt_) {
                    return false;
                }
            }
        }
    }
    return true;
}

Status AudioServerSinkPlugin::Start()
{
    MEDIA_LOG_I("Start entered.");
    if (audioRenderer_ != nullptr) {
        SwrContext* swrContext = swr_alloc();
        if (swrContext == nullptr) {
            MEDIA_LOG_E("cannot allocate swr context");
            return Status::ERROR_NO_MEMORY;
        }
        int64_t layout {0};
        if(rendererParams_.channelCount == 1) {
            layout = AV_CH_LAYOUT_MONO;
        } else if(rendererParams_.channelCount == 2) {
            layout = AV_CH_LAYOUT_STEREO;
        }

        swrContext = swr_alloc_set_opts(swrContext, layout, AV_SAMPLE_FMT_S16,
                                        rendererParams_.sampleRate, layout, srcFfmpegFmt_, rendererParams_.sampleRate,
                                        0, nullptr);
        if (swrContext == nullptr) {
            MEDIA_LOG_E(" swr_alloc_set_opts set fail");
            return Status::ERROR_NO_MEMORY;
        }
        if (swr_init(swrContext) != 0) {
            MEDIA_LOG_E("swr init error");
            return Status::ERROR_UNKNOWN;
        }
        swrCtx_ = std::shared_ptr<SwrContext>(swrContext, [](SwrContext* ptr) {
            if (ptr) {
                swr_free(&ptr);
            }
        });
        if (srcFrameSize_ == 0)
        {
            if (aacProfile_ == AudioAacProfile::LC) {
                srcFrameSize_ = 1024;
            } else if(aacProfile_ == AudioAacProfile::HE_PS) {
                srcFrameSize_ = 2048;
            } else { // mp3
                srcFrameSize_ = 1152;
            }
        }
        srcBytesPerSample_ = av_get_bytes_per_sample(srcFfmpegFmt_) * rendererParams_.channelCount;
        if (needReformat_) {
            auto resampleSize = av_samples_get_buffer_size(nullptr, rendererParams_.channelCount,
                                                           srcFrameSize_, AV_SAMPLE_FMT_S16, 0);
            resampleCache_ .reserve(resampleSize);
            resampleChannelAddr_.reserve(rendererParams_.channelCount);
            auto tmp = resampleChannelAddr_.data();
            av_samples_fill_arrays(tmp, nullptr, resampleCache_.data(), rendererParams_.channelCount,
                                   srcFrameSize_, srcFfmpegFmt_, 0);
        }
        auto supportedEncodingTypes = AudioStandard::AudioRenderer::GetSupportedEncodingTypes();
        for (auto& supportedEncodingType : supportedEncodingTypes) {
            if (supportedEncodingType == AudioStandard::ENCODING_PCM) {
                rendererParams_.encodingType = AudioStandard::ENCODING_PCM;
                break;
            }
        }
        int ret = audioRenderer_->SetParams(rendererParams_);
        if (ret == 0) {
            MEDIA_LOG_I("audioRenderer_ SetParams() success");
        } else {
            MEDIA_LOG_E("audioRenderer_ SetParams() fail");
            return Status::ERROR_UNKNOWN;
        }
        if (audioRenderer_->Start()) {
            MEDIA_LOG_I("audioRenderer_ Start() success");
            return Status::OK;
        } else {
            MEDIA_LOG_E("audioRenderer_ Start() fail");
        }
    }
    return Status::ERROR_UNKNOWN;
}

Status AudioServerSinkPlugin::Stop()
{
    MEDIA_LOG_I("Stop entered.");
    if (audioRenderer_ != nullptr) {
        if (audioRenderer_->Stop()) {
            MEDIA_LOG_I("audioRenderer_ Stop() success");
            return Status::OK;
        } else {
            MEDIA_LOG_E("audioRenderer_ Stop() fail");
        }
    }
    return Status::ERROR_UNKNOWN;
}

Status AudioServerSinkPlugin::GetParameter(Tag tag, ValueType& value)
{
    MEDIA_LOG_I("GetParameter entered.");
    AudioStandard::AudioRendererParams params;
    if (!audioRenderer_ || !audioRenderer_->GetParams(params)) {
        MEDIA_LOG_E("audioRenderer_ GetParams() fail");
        return Status::ERROR_UNKNOWN;
    }
    switch (tag) {
        case Tag::AUDIO_SAMPLE_RATE: {
            if (params.sampleRate != rendererParams_.sampleRate) {
                MEDIA_LOG_W("samplingRate has changed from %" PUBLIC_LOG "u to %" PUBLIC_LOG "u",
                            rendererParams_.sampleRate, params.sampleRate);
            }
            value = params.sampleRate;
            break;
        }
        case Tag::AUDIO_CHANNELS: {
            if (params.channelCount != rendererParams_.channelCount) {
                MEDIA_LOG_W("channelCount has changed from %" PUBLIC_LOG "u to %" PUBLIC_LOG "u",
                            rendererParams_.channelCount, params.channelCount);
            }
            value = params.channelCount;
            break;
        }
        case Tag::MEDIA_BITRATE: {
            value = bitRate_;
            break;
        }
        case Tag::AUDIO_SAMPLE_FORMAT: {
            if (params.sampleFormat != rendererParams_.sampleFormat) {
                MEDIA_LOG_W("sampleFormat has changed from %" PUBLIC_LOG "u to %" PUBLIC_LOG "u",
                            rendererParams_.sampleFormat, params.sampleFormat);
            }
            value = params.sampleFormat;
            break;
        }
        default:
            MEDIA_LOG_I("Unknown key");
            break;
    }
    return Status::OK;
}

bool AudioServerSinkPlugin::AssignSampleRateIfSupported(uint32_t sampleRate)
{
    AudioStandard::AudioSamplingRate aRate = AudioStandard::SAMPLE_RATE_8000;
    if (!SampleRateNum2Enum(sampleRate, aRate)) {
        MEDIA_LOG_E("sample rate %" PUBLIC_LOG PRIu32 "not supported", sampleRate);
        return false;
    }
    auto supportedSampleRateList = OHOS::AudioStandard::AudioRenderer::GetSupportedSamplingRates();
    if (supportedSampleRateList.empty()) {
        MEDIA_LOG_E("GetSupportedSamplingRates() fail");
        return false;
    }
    for (const auto& rate : supportedSampleRateList) {
        if (rate == aRate) {
            rendererParams_.sampleRate = rate;
            MEDIA_LOG_D("sampleRate: %" PUBLIC_LOG "u", rendererParams_.sampleRate);
            return true;
        }
    }
    return false;
}

bool AudioServerSinkPlugin::AssignChannelNumIfSupported(uint32_t channelNum)
{
    if (channelNum > 2) { // 2
        MEDIA_LOG_E("Unsupported channelNum: %" PUBLIC_LOG PRIu32, channelNum);
        return false;
    }
    AudioStandard::AudioChannel aChannel = AudioStandard::MONO;
    if (!ChannelNumNum2Enum(channelNum, aChannel)) {
        MEDIA_LOG_E("sample rate %" PUBLIC_LOG PRIu32 "not supported", channelNum);
        return false;
    }
    auto supportedChannelsList = OHOS::AudioStandard::AudioRenderer::GetSupportedChannels();
    if (supportedChannelsList.empty()) {
        MEDIA_LOG_E("GetSupportedChannels() fail");
        return false;
    }
    for (const auto& channel : supportedChannelsList) {
        if (channel == aChannel) {
            rendererParams_.channelCount = channel;
            MEDIA_LOG_D("channelCount: %" PUBLIC_LOG "u", rendererParams_.channelCount);
            return true;
        }
    }
    return false;
}

bool AudioServerSinkPlugin::AssignSampleFmtIfSupported(Plugin::AudioSampleFormat pluginFormat)
{
    AudioStandard::AudioSampleFormat stdFmt = AudioStandard::AudioSampleFormat::INVALID_WIDTH;
    if (!PluginFmt2SampleFmt(pluginFormat, stdFmt)) {
        MEDIA_LOG_E("sample format %" PUBLIC_LOG "hhu not supported", pluginFormat);
        return false;
    }
    auto supportedStdFormatsList = OHOS::AudioStandard::AudioRenderer::GetSupportedFormats();
    if (supportedStdFormatsList.empty()) {
        MEDIA_LOG_E("GetSupportedFormats() fail");
        return false;
    }
    for (const auto& fmt : supportedStdFormatsList) {
        if (fmt == stdFmt) {
            rendererParams_.sampleFormat = fmt;
            MEDIA_LOG_D("pluginFormat: %" PUBLIC_LOG "u", rendererParams_.sampleFormat);
            return true;
        }
    }
    return false;
}

Status AudioServerSinkPlugin::SetParameter(Tag tag, const ValueType& value)
{
    MEDIA_LOG_I("SetParameter entered.");
    switch (tag) {
        case Tag::AUDIO_SAMPLE_RATE: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                if (!AssignSampleRateIfSupported(Plugin::AnyCast<uint32_t>(value))) {
                    MEDIA_LOG_E("sampleRate is not supported by audio renderer");
                    return Status::ERROR_INVALID_PARAMETER;
                }
            }
            break;
        }
        case Tag::AUDIO_CHANNELS: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                if (!AssignChannelNumIfSupported(Plugin::AnyCast<uint32_t>(value))) {
                    MEDIA_LOG_E("channelNum is not supported by audio renderer");
                    return Status::ERROR_INVALID_PARAMETER;
                }
            }
            break;
        }
        case Tag::MEDIA_BITRATE: {
            if (value.SameTypeWith(typeid(int64_t))) {
                bitRate_ = Plugin::AnyCast<int64_t>(value);
                MEDIA_LOG_D("bitRate_: %" PUBLIC_LOG PRId64, bitRate_);
            }
            break;
        }
        case Tag::AUDIO_SAMPLE_FORMAT: {
            if (value.SameTypeWith(typeid(AudioSampleFormat))) {
                srcPluginFmt_ = Plugin::AnyCast<AudioSampleFormat>(value);
                auto iter = g_reverseFormatMap.find(srcPluginFmt_);
                if (iter != g_reverseFormatMap.end()) {
                    srcFfmpegFmt_ = g_reverseFormatMap.find(srcPluginFmt_)->second;
                }
                needReformat_ = CheckReformat();
                if (needReformat_) {
                    rendererParams_.sampleFormat = AudioStandard::AudioSampleFormat::SAMPLE_S16LE;
                } else {
                    if (!AssignSampleFmtIfSupported(srcPluginFmt_)) {
                        MEDIA_LOG_E("sampleFormat is not supported by audio renderer");
                        return Status::ERROR_INVALID_PARAMETER;
                    }
                }
            }
            break;
        }
        case Tag::AUDIO_SAMPLE_PER_FRAME: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                srcFrameSize_ = Plugin::AnyCast<uint32_t>(value);
                MEDIA_LOG_I("SetParameter srcFrameSize_ = %" PUBLIC_LOG "d", srcFrameSize_);
            }
            break;
        }
        default:
            MEDIA_LOG_I("Unknown key");
            break;
    }
    return Status::OK;
}

Status AudioServerSinkPlugin::GetVolume(float& volume)
{
    MEDIA_LOG_I("GetVolume entered.");
    if (audioRenderer_ != nullptr) {
        volume = audioRenderer_->GetVolume();
        return Status::OK;
    } else {
        return Status::ERROR_UNKNOWN;
    }
}

Status AudioServerSinkPlugin::SetVolume(float volume)
{
    MEDIA_LOG_I("SetVolume entered.");
    if (audioRenderer_ != nullptr) {
        int32_t ret = audioRenderer_->SetVolume(volume);
        return ret == OHOS::AudioStandard::SUCCESS ? Status::OK : Status::ERROR_UNKNOWN;
    } else {
        return Status::ERROR_UNKNOWN;
    }
}

Status AudioServerSinkPlugin::Pause()
{
    MEDIA_LOG_I("Pause entered.");
    if (audioRenderer_ != nullptr) {
        if (audioRenderer_->Pause()) {
            MEDIA_LOG_I("audioRenderer_ Pause() success");
            return Status::OK;
        } else {
            MEDIA_LOG_E("audioRenderer_ Pause() fail");
        }
    }
    return Status::ERROR_UNKNOWN;
}

Status AudioServerSinkPlugin::GetLatency(uint64_t& nanoSec)
{
    MEDIA_LOG_I("GetLatency entered.");
    if (audioRenderer_ != nullptr) {
        uint64_t microSec = 0;
        int32_t ret = audioRenderer_->GetLatency(microSec);
        nanoSec = microSec * TIME_MS_TO_NS;
        return ret == AudioStandard::SUCCESS ? Status::OK : Status::ERROR_UNKNOWN;
    } else {
        return Status::ERROR_UNKNOWN;
    }
}

Status AudioServerSinkPlugin::Write(const std::shared_ptr<Buffer>& input)
{
    MEDIA_LOG_I("Write entered.");
    if (audioRenderer_ == nullptr) {
        MEDIA_LOG_I("audioRenderer_ invalid.");
        return Status::ERROR_UNKNOWN;
    }
    auto mem = input->GetMemory();
    uint8_t* sampleData = nullptr;
    int32_t nbSamples = 0;
    int32_t ret = 0;
    if (needReformat_) {
        std::vector<const uint8_t*> inputData(rendererParams_.channelCount);
        size_t lineSize = mem->GetSize() / rendererParams_.channelCount;
        inputData[0] = mem->GetReadOnlyData();
        if (av_sample_fmt_is_planar(srcFfmpegFmt_)) {

            for (int i = 1; i < rendererParams_.channelCount; ++i) {
                inputData[i] = inputData[i-1] + lineSize;
            }
        }
        auto res = swr_convert(swrCtx_.get(), resampleChannelAddr_.data(), srcFrameSize_,
                               inputData.data(), srcFrameSize_);
        if (res < 0) {
            MEDIA_LOG_E("resample input failed");
            nbSamples = 0;
        } else {
            sampleData = resampleCache_.data();
            nbSamples = res;
        }
        ret = audioRenderer_->Write(const_cast<uint8_t *>(sampleData), nbSamples);
    } else {
        ret = audioRenderer_->Write(const_cast<uint8_t *>(mem->GetReadOnlyData()), mem->GetSize());
    }
    return (ret > 0) ? Status::OK : Status::ERROR_UNKNOWN;
}

Status AudioServerSinkPlugin::Flush()
{
    MEDIA_LOG_I("Flush entered.");
    if (audioRenderer_ != nullptr) {
        if (audioRenderer_->Flush()) {
            MEDIA_LOG_I("audioRenderer_ Flush() success");
            return Status::OK;
        } else {
            MEDIA_LOG_E("audioRenderer_ Flush() fail");
        }
    }
    return Status::ERROR_UNKNOWN;
}
} // namespace AuSrSinkPlugin
} // namespace Media
} // namespace OHOS