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

#ifndef HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_PARAMS_MAP_H
#define HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_PARAMS_MAP_H

#include "codec_component_type.h"
#include "utils/constants.h"

namespace OHOS {
namespace Media {
namespace Plugin {
const static std::pair<::AudioSampleFormat, Plugin::AudioSampleFormat> g_sampleFormatMap[] = {
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_U8, Plugin::AudioSampleFormat::U8},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_S16, Plugin::AudioSampleFormat::S16},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_S32, Plugin::AudioSampleFormat::S32},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_FLOAT, Plugin::AudioSampleFormat::F32},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_DOUBLE, Plugin::AudioSampleFormat::F64},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_U8P, Plugin::AudioSampleFormat::U8P},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_S16P, Plugin::AudioSampleFormat::S16P},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_S32P, Plugin::AudioSampleFormat::S32P},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_FLOATP, Plugin::AudioSampleFormat::F32P},
    {::AudioSampleFormat::AUDIO_SAMPLE_FMT_DOUBLEP, Plugin::AudioSampleFormat::F64P},
};

//const static std::pair<::AudioSampleRate, uint32_t> g_sampleRateMap[] = {
//    {::AudioSampleRate::AUD_SAMPLE_RATE_8000, 8000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_12000, 12000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_11025, 11025},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_16000, 16000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_22050, 22050},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_24000, 24000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_32000, 32000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_44100, 44100},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_48000, 48000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_64000, 64000},
//    {::AudioSampleRate::AUD_SAMPLE_RATE_96000, 96000},
//};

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

//const static std::pair<::AudioSoundMode, Plugin::AudioChannelLayout> g_channelLayoutMap[] = {
//    {::AudioSoundMode::AUD_SOUND_MODE_MONO, Plugin::AudioChannelLayout::MONO},
//    {::AudioSoundMode::AUD_SOUND_MODE_STEREO, Plugin::AudioChannelLayout::STEREO},
//};

//const static std::pair<::StreamFlagType, uint64_t> g_bufferFlagMap[] = {
//    {::StreamFlagType::STREAM_FLAG_EOS, BUFFER_FLAG_EOS},
//};

const static std::pair<::Profile, Plugin::AudioAacProfile> g_aacProfileMap[] = {
    {::Profile::AAC_LC_PROFILE, Plugin::AudioAacProfile::LC},
    {::Profile::AAC_MAIN_PROFILE, Plugin::AudioAacProfile::MAIN},
    {::Profile::AAC_HE_V1_PROFILE, Plugin::AudioAacProfile::HE},
    {::Profile::AAC_HE_V2_PROFILE, Plugin::AudioAacProfile::HE_PS},
    {::Profile::AAC_LD_PROFILE, Plugin::AudioAacProfile::LD},
    {::Profile::AAC_ELD_PROFILE, Plugin::AudioAacProfile::ELD},
};

//const static std::pair<::AvCodecMime, std::string> mimeMap[] = {
//    {::AvCodecMime::MEDIA_MIMETYPE_AUDIO_MP3, OHOS::Media::MEDIA_MIME_AUDIO_MPEG},
//    {::AvCodecMime::MEDIA_MIMETYPE_AUDIO_PCM, OHOS::Media::MEDIA_MIME_AUDIO_RAW},
//};

const static std::pair<::CodecType, Plugin::CodecType> codecTypeMap[] = {
    {::CodecType::VIDEO_DECODER, Plugin::CodecType::VIDEO_DECODER},
    {::CodecType::VIDEO_ENCODER, Plugin::CodecType::VIDEO_ENCODER},
    {::CodecType::AUDIO_DECODER, Plugin::CodecType::AUDIO_DECODER},
    {::CodecType::AUDIO_ENCODER, Plugin::CodecType::AUDIO_ENCODER},
};

//const static std::pair<int32_t, Status> retStatusMap[] = {
//    {CODEC_SUCCESS,        Status::OK},
//    {CODEC_ERR_UNKNOWN,    Status::ERROR_UNKNOWN},
//    {CODEC_RECEIVE_EOS,    Status::END_OF_STREAM},
//    {CODEC_ERR_INVALID_OP, Status::ERROR_INVALID_OPERATION},
//    {CODEC_ERR_INVALID_PARAMETER, Status::ERROR_INVALID_PARAMETER},
//    {CODEC_ERR_AGAIN, Status::ERROR_AGAIN},
//    {CODEC_ERR_NO_MEMORY, Status::ERROR_NO_MEMORY},
//};

const std::map<AVCodecID, ::AvCodecRole> g_idRoleMap = {
    {AV_CODEC_ID_MP3, ::AvCodecRole::MEDIA_ROLETYPE_AUDIO_MP3},
    {AV_CODEC_ID_AAC, ::AvCodecRole::MEDIA_ROLETYPE_AUDIO_AAC},
};

// bool indicates whether decoder or not
const std::tuple<AVMediaType, bool, ::CodecType> g_mediaTypeMap[] = {
    {AVMediaType::AVMEDIA_TYPE_AUDIO, true, ::CodecType::AUDIO_DECODER},
    {AVMediaType::AVMEDIA_TYPE_AUDIO, false, ::CodecType::AUDIO_ENCODER},
    {AVMediaType::AVMEDIA_TYPE_VIDEO, true, ::CodecType::VIDEO_DECODER},
    {AVMediaType::AVMEDIA_TYPE_VIDEO, false, ::CodecType::VIDEO_ENCODER},
};

struct HCodecWrapper {
    std::shared_ptr<HCodec> hCodec_ {};
    std::weak_ptr<HCodecStub> hCodecStub_ {};
    OHOS::Media::OSAL::Mutex hCodecStubMutex_ {};
};

/**
 * Save the plugin pointer according to the plugin name
 *
 * @key Indicates the name of a plugin
 * @value pointer to HCodecWrapper
 */
std::map<std::string, std::shared_ptr<HCodecWrapper>> g_PluginCodecMap;

/**
 * Save the relation between package name and plugin name
 *
 * @key package name
 * @value The name of a plugin
 */
std::multimap<std::string, std::string> g_CodecPackageMap;

std::map<std::string, std::shared_ptr<const AVCodec>> g_codecMap;
std::vector<CodecCompCapability> g_allCapability;
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_PARAMS_MAP_H
