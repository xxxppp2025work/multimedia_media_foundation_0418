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

#define HST_LOG_TAG "CodecAdapter"

#include "codec_adapter.h"

#include <utility>
#include <functional>

#include "foundation/log.h"
#include "foundation/osal/thread/scoped_lock.h"
#include "interface/codec_plugin.h"
#include "utils/constants.h"

namespace OHOS {
namespace Media {
namespace Plugin {
class HCodecStub {
public:
    explicit HCodecStub(std::shared_ptr<HCodec>  hCodec) : hCodec_(std::move(hCodec)){}
    ~HCodecStub()
    {
        Deinit();
    }

    int32_t Init()
    {
        if (!inited_) {
            if (!hCodec_->Init) {
                return -1;
            }
            auto ret = hCodec_->Init();
            if (ret == 0) {
                inited_ = true;
            }
            return ret;
        }
        return 0;
    }

private:
    int32_t Deinit()
    {
        if (inited_) {
            if (!hCodec_->Deinit) {
                return -1;
            }
            auto ret = hCodec_->Deinit();
            if (ret == 0) {
                inited_ = false;
            }
            return ret;
        }
        return 0;
    }
    bool inited_{false};
    std::shared_ptr<HCodec> hCodec_;
};

struct HCodecWrapper {
    std::shared_ptr<HCodec> hCodec_{};
    std::weak_ptr<HCodecStub> hCodecStub_{};
    OHOS::Media::OSAL::Mutex hCodecStubMutex_{};
};

std::map<std::string, std::shared_ptr<HCodecWrapper>> g_PluginCodecMap;
std::multimap<std::string, std::string> g_CodecStoreMap;

bool TranslateCapToPluginDef(const CodecCapbility& capability, CodecPluginDef& def, const std::string& storeName);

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
//{
//    MEDIA_LOG_W("using default translates function, always return false");
//    return false;
//}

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
/***
 *
 * @tparam T tag type
 * @tparam U param type
 * @param tag
 * @param pluginValue
 * @param paramConsumer
 * @return
 */
template <typename T, typename U>
Status TranslateThenConsumeParam(Tag tag, const Plugin::ValueType& pluginValue,
                                 const std::function<int32_t(const Param&)>& paramConsumer);

/***
 *
 * @tparam T param type
 * @tparam U tag type
 * @param key
 * @param param
 * @param tagConsumer
 * @return
 */
template <typename T, typename U>
Status ProductThenTranslateTag(Tag tag, const std::function<int32_t(Param&)>& paramProducer,
                                   Plugin::ValueType& pluginValue);

using TranslateThenConsumeParamFunc =
        std::function<Status(Tag, const Plugin::ValueType&, const std::function<int32_t(const Param&)>&)>;
using ProductThenTranslateTagFunc =
        std::function<Status(Tag, const std::function<int32_t(Param&)>&, Plugin::ValueType&)>;

const static std::tuple<::ParamKey, Tag, TranslateThenConsumeParamFunc, ProductThenTranslateTagFunc>
        g_paramTagMap[] = {
        {::ParamKey::KEY_BITRATE, Tag::MEDIA_BITRATE, TranslateThenConsumeParam<int64_t, uint32_t>,
                ProductThenTranslateTag<uint32_t, int64_t>},
        {::ParamKey::KEY_SAMPLE_RATE, Tag::AUDIO_SAMPLE_RATE, TranslateThenConsumeParam<uint32_t, uint32_t>,
                ProductThenTranslateTag<uint32_t, uint32_t>},
        {::ParamKey::KEY_AUDIO_SAMPLE_FORMAT, Tag::AUDIO_SAMPLE_FORMAT,
                TranslateThenConsumeParam<Plugin::AudioSampleFormat, ::AudioSampleFormat>,
                ProductThenTranslateTag<::AudioSampleFormat, Plugin::AudioSampleFormat>},
        {::ParamKey::KEY_CHANNEL_COUNT, Tag::AUDIO_CHANNELS, TranslateThenConsumeParam<uint32_t, uint32_t>,
                ProductThenTranslateTag<uint32_t, uint32_t>},
        {::ParamKey::KEY_POINT_NUM_PER_FRAME, Tag::AUDIO_SAMPLE_PER_FRAME,
                TranslateThenConsumeParam<uint32_t, uint32_t>,
                ProductThenTranslateTag<uint32_t, uint32_t>},
        {::ParamKey::KEY_SOUND_MODE, Tag::AUDIO_CHANNEL_LAYOUT,
                TranslateThenConsumeParam<::AudioSoundMode, Plugin::AudioChannelLayout>,
                ProductThenTranslateTag<Plugin::AudioChannelLayout, ::AudioSoundMode>},
};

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

const static std::pair<::AudioSampleRate, uint32_t> g_sampleRateMap[] = {
        {::AudioSampleRate::AUD_SAMPLE_RATE_8000, 8000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_12000, 12000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_11025, 11025},
        {::AudioSampleRate::AUD_SAMPLE_RATE_16000, 16000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_22050, 22050},
        {::AudioSampleRate::AUD_SAMPLE_RATE_24000, 24000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_32000, 32000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_44100, 44100},
        {::AudioSampleRate::AUD_SAMPLE_RATE_48000, 48000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_64000, 64000},
        {::AudioSampleRate::AUD_SAMPLE_RATE_96000, 96000},
};

const static std::pair<::AudioSoundMode, Plugin::AudioChannelLayout> g_channelLayoutMap[] = {
        {::AudioSoundMode::AUD_SOUND_MODE_MONO, Plugin::AudioChannelLayout::MONO},
        {::AudioSoundMode::AUD_SOUND_MODE_STEREO, Plugin::AudioChannelLayout::STEREO},
};

const static std::pair<::StreamFlagType, uint64_t> g_bufferFlagMap[] = {
        {::StreamFlagType::STREAM_FLAG_EOS, BUFFER_FLAG_EOS},
};

const static std::pair<::Profile, Plugin::AudioAacProfile> g_profileMap[] = {
        {::Profile::AAC_LC_PROFILE, Plugin::AudioAacProfile::LC},
        {::Profile::AAC_MAIN_PROFILE, Plugin::AudioAacProfile::MAIN},
        {::Profile::AAC_HE_V1_PROFILE, Plugin::AudioAacProfile::HE},
        {::Profile::AAC_HE_V2_PROFILE, Plugin::AudioAacProfile::HE_PS},
        {::Profile::AAC_LD_PROFILE, Plugin::AudioAacProfile::LD},
        {::Profile::AAC_ELD_PROFILE, Plugin::AudioAacProfile::ELD},
};

template<typename T, typename U>
static bool TranslatesByMap(const T& t, U& u, const std::pair<T, U>* transMap, size_t mapSize)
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
static bool ReverseTranslatesByMap(const U& u, T& t, const std::pair<T, U>* transMap, size_t mapSize)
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
bool Translates(const ::AvCodecMime& avCodecMime, std::string& mime)
{
    const static std::pair<::AvCodecMime , std::string> mimeMap[] = {
            {::AvCodecMime::MEDIA_MIMETYPE_AUDIO_MP3, OHOS::Media::MEDIA_MIME_AUDIO_MPEG},
            {::AvCodecMime::MEDIA_MIMETYPE_AUDIO_PCM, OHOS::Media::MEDIA_MIME_AUDIO_RAW},
    };
    return TranslatesByMap<::AvCodecMime, std::string>(avCodecMime, mime, mimeMap, sizeof(mimeMap) / sizeof(mimeMap[0]));
}

template<>
bool Translates(const ::CodecType& codecType, Plugin::CodecType& pluginCodeType)
{
    const static std::pair<::CodecType, Plugin::CodecType> codecTypeMap[] = {
            {::CodecType::VIDEO_DECODER, Plugin::CodecType::VIDEO_DECODER},
            {::CodecType::VIDEO_ENCODER, Plugin::CodecType::VIDEO_ENCODER},
            {::CodecType::AUDIO_DECODER, Plugin::CodecType::AUDIO_DECODER},
            {::CodecType::AUDIO_ENCODER, Plugin::CodecType::AUDIO_ENCODER},
    };
    return TranslatesByMap(codecType, pluginCodeType, codecTypeMap, sizeof(codecTypeMap) / sizeof(codecTypeMap[0]));
}

template<>
bool Translates(const ::AudioSampleFormat& format, Plugin::AudioSampleFormat& pluginFormat)
{
    return TranslatesByMap(format, pluginFormat, g_sampleFormatMap, sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const Plugin::AudioSampleFormat& pluginFormat, ::AudioSampleFormat& format)
{
    return ReverseTranslatesByMap(pluginFormat, format, g_sampleFormatMap, sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const ::AudioSampleRate& sampleRate, uint32_t& pluginRate)
{
    return TranslatesByMap(sampleRate, pluginRate, g_sampleRateMap, sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const uint32_t& pluginRate, ::AudioSampleRate& sampleRate)
{
    return ReverseTranslatesByMap(pluginRate, sampleRate, g_sampleRateMap, sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template <>
bool Translates(const ::AudioSoundMode& soundMode, Plugin::AudioChannelLayout& layout)
{
    return TranslatesByMap(soundMode, layout, g_channelLayoutMap, sizeof(g_channelLayoutMap) / sizeof(g_channelLayoutMap[0]));
}

template <>
bool Translates(const Plugin::AudioChannelLayout& layout, ::AudioSoundMode& soundMode)
{
    return ReverseTranslatesByMap(layout, soundMode, g_channelLayoutMap, sizeof(g_channelLayoutMap) / sizeof(g_channelLayoutMap[0]));
}

template <>
bool Translates(const uint32_t& hdi, int64_t& plugin)
{
    plugin = hdi;
    return true;
}

template <>
bool Translates(const int64_t& plugin, uint32_t& hdi)
{
    hdi = plugin;
    return true;
}

template <>
bool Translates(const ::StreamFlagType& hdi, uint64_t& pluginFlag)
{
    return TranslatesByMap(hdi, pluginFlag, g_bufferFlagMap, sizeof(g_bufferFlagMap) / sizeof(g_bufferFlagMap[0]));
}

template <>
bool Translates(const uint64_t& pluginFlag, ::StreamFlagType& hdi)
{
    return ReverseTranslatesByMap(pluginFlag, hdi, g_bufferFlagMap, sizeof(g_bufferFlagMap) / sizeof(g_bufferFlagMap[0]));
}

template<>
bool Translates(const ::Profile& hdiProfile, Plugin::AudioAacProfile& aacProfile)
{
    return TranslatesByMap(hdiProfile, aacProfile, g_profileMap, sizeof(g_profileMap) / sizeof (g_profileMap[0]));
}

template<>
bool Translates(const Plugin::AudioAacProfile& aacProfile, ::Profile& hdiProfile)
{
    return ReverseTranslatesByMap(aacProfile, hdiProfile, g_profileMap, sizeof(g_profileMap) / sizeof (g_profileMap[0]));
}

void TranslateAudioPortCapSampleFormats(const AudioPortCap& audioPortCap, Capability& capability)
{
    // sample format
    std::vector<Plugin::AudioSampleFormat> formats;
    for (int32_t sampleFormat: audioPortCap.sampleFormats) {
        if (sampleFormat == AUDIO_SAMPLE_FMT_INVALID) {
            break;
        }
        AudioSampleFormat format;
        if (Translates(static_cast<::AudioSampleFormat>(sampleFormat), format)) {
            formats.emplace_back(format);
        }
    }
    if (!formats.empty()) {
        if (formats.size() == 1) {
            capability.AppendFixedKey(Capability::Key::AUDIO_SAMPLE_FORMAT, formats[0]);
        } else {
            capability.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_FORMAT, formats);
        }
    }
}

void TranslateAudioPortCapSampleRates(const AudioPortCap& audioPortCap, Capability& capability) {
    std::vector<uint32_t> sampleRates;
    for (int32_t sampleRate: audioPortCap.sampleRate) {
        if (sampleRate == AUD_SAMPLE_RATE_INVALID) {
            break;
        }
        uint32_t pluginRate;
        if (Translates(static_cast<::AudioSampleRate>(sampleRate), pluginRate)) {
            sampleRates.emplace_back(pluginRate);
        }
    }
    if (!sampleRates.empty()) {
        if (sampleRates.size() == 1) {
            capability.AppendFixedKey(Capability::Key::AUDIO_SAMPLE_RATE, sampleRates[0]);
        } else {
            capability.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_RATE, sampleRates);
        }
    }
}

void TranslateAudioAacProfiles(const CodecCapbility& codecCapability, Capability& pluginCap)
{
    if (codecCapability.mime != MEDIA_MIMETYPE_AUDIO_AAC) {
        return;
    }
    std::vector<Plugin::AudioAacProfile> profiles;
    for (int32_t profile : codecCapability.supportProfiles) {
        if (profile == INVALID_PROFILE) {
            break;
        }
        Plugin::AudioAacProfile aacProfile;
        if (Translates(static_cast<::Profile>(profile), aacProfile)) {
            profiles.emplace_back(aacProfile);
        }
    }
    if (!profiles.empty()) {
        if (profiles.size() == 1) {
            pluginCap.AppendFixedKey(Capability::Key::AUDIO_AAC_PROFILE, profiles[0]);
        } else {
            pluginCap.AppendDiscreteKeys(Capability::Key::AUDIO_AAC_PROFILE, profiles);
        }
    }
}


void TranslateAudioPortCapChannels(const AudioPortCap& audioPortCap, Capability& capability)
{
    std::vector<uint32_t> channels;
    for (int32_t channel: audioPortCap.channelCount) {
        if (channel == -1) {
            break;
        }
        channels.emplace_back(channel);
    }
    if (!channels.empty()) {
        if (channels.size() == 1) {
            capability.AppendFixedKey(Capability::Key::AUDIO_CHANNELS,channels[0]);
        } else {
            capability.AppendDiscreteKeys(Capability::Key::AUDIO_CHANNELS, channels);
        }
    }
}

bool TranslateAudioDecoderCap(const CodecCapbility& cap, CodecPluginDef& def)
{
    if (cap.type != ::CodecType::AUDIO_DECODER) {
        return false;
    }
    Capability inPluginCap;
    Capability outPluginCap;

    // input caps
    if (!Translates(cap.mime, inPluginCap.mime)) {
        MEDIA_LOG_W("cap mime %d mismatched", cap.mime);
        return false;
    }
    TranslateAudioAacProfiles(cap, inPluginCap);
    TranslateAudioPortCapSampleRates(cap.Port.audio, inPluginCap);
    TranslateAudioPortCapChannels(cap.Port.audio, inPluginCap);
    switch (cap.mime) {
        // check for mp3
        case MEDIA_MIMETYPE_AUDIO_MP3:
            inPluginCap.AppendFixedKey<uint32_t>(Capability::Key::AUDIO_MPEG_VERSION, 1)
                    .AppendIntervalKey<uint32_t>(Capability::Key::AUDIO_MPEG_LAYER, 1, 3); // 3
            break;
        default:
            break;
    }
    outPluginCap.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    TranslateAudioPortCapSampleFormats(cap.Port.audio,outPluginCap);

    def.inCaps.emplace_back(inPluginCap);
    def.outCaps.emplace_back(outPluginCap);
    return true;
}

bool TranslateCapability(const CodecCapbility& cap, CodecPluginDef& def)
{
    switch (cap.type) {
        case ::CodecType::AUDIO_DECODER:
            // in caps
            return TranslateAudioDecoderCap(cap, def);
        case ::CodecType::VIDEO_DECODER: {
            // todo
            break;
        }
        case ::CodecType::AUDIO_ENCODER: {
            // todo
            break;
        }
        case ::CodecType::VIDEO_ENCODER: {
            // todo
            break;
        }
        default:
            break;
    }
    return false;
}

std::shared_ptr<CodecPlugin> HCodecCreator(const std::string& name)
{
    return std::make_shared<CodecAdapter>(name);
}

bool TranslateCapToPluginDef(const CodecCapbility& capability, CodecPluginDef& def, const std::string& storeName)
{
    if (!Translates(capability.type, def.codecType)) {
        MEDIA_LOG_E("codec type of plugin %s.%s mismatched", storeName.c_str(), capability.name);
        return false;
    }
    if (!TranslateCapability(capability, def)) {
        MEDIA_LOG_E("codec capability of plugin %s.%s translate failed", storeName.c_str(), capability.name);
        return false;
    }
    def.name = storeName + "." + capability.name;
    def.creator = HCodecCreator;
    return true;
}

Status TranslateRets(const int32_t& ret)
{
    const static std::pair<int32_t, Status> retStatusMap[] = {
            {CODEC_SUCCESS,        Status::OK},
            {CODEC_ERR_UNKNOWN,    Status::ERROR_UNKNOWN},
            {CODEC_RECEIVE_EOS,    Status::END_OF_STREAM},
            {CODEC_ERR_INVALID_OP, Status::ERROR_WRONG_STATE},
            {CODEC_ERR_INVALID_PARAMETER, Status::ERROR_INVALID_PARAMETER},
            {CODEC_ERR_AGAIN, Status::ERROR_AGAIN},
            {CODEC_ERR_NO_MEMORY, Status::ERROR_NO_MEMORY},
    };
    Status status = Status::ERROR_UNKNOWN;
    TranslatesByMap(ret, status, retStatusMap, sizeof(retStatusMap)/ sizeof(retStatusMap[0]));
    return status;
}


template <typename T, typename U>
Status TranslateThenConsumeParam(Tag tag, const Plugin::ValueType& pluginValue,
                                 const std::function<int32_t(const Param&)>& paramConsumer)
{
    ::ParamKey key;
    bool foundKey = false;
    for (const auto& item : g_paramTagMap) {
        if (tag == std::get<1>(item)) {
            key = std::get<0>(item);
            foundKey = true;
            break;
        }
    }
    if (!foundKey) {
        MEDIA_LOG_E("Tag(%d) has no ParamKey to match", tag);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    if (pluginValue.Type() != typeid(T)) {
        MEDIA_LOG_E("Tag(%d) value type mismatch", tag);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    auto t = Plugin::AnyCast<T>(pluginValue);
    U u;
    if (!Translates<T, U>(t, u)) {
        MEDIA_LOG_E("failed to translate value of Tag(%d) into ParamKey(%d) value", tag, key);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    ::Param param;
    param.key = key;
    param.size = sizeof(U);
    param.val = &u;
    auto res = paramConsumer(param);
    if (res != CODEC_SUCCESS) {
        MEDIA_LOG_E("consumer %d failed with hdi code %d", key, res);
    }
    return TranslateRets(res);
}

template <typename T, typename U>
Status ProductThenTranslateTag(Plugin::Tag tag, const std::function<int32_t(Param&)>& paramProducer,
                                Plugin::ValueType& pluginValue)
{
    ::ParamKey key;
    bool foundKey = false;
    for (const auto& item : g_paramTagMap) {
        if (tag == std::get<1>(item)) {
            key = std::get<0>(item);
            foundKey = true;
            break;
        }
    }
    if (!foundKey) {
        MEDIA_LOG_E("ParamKey(%d) has no tag to match", key);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    ::Param param;
    param.key = key;
    auto res = paramProducer(param);
    if (res != CODEC_SUCCESS) {
        MEDIA_LOG_E("param producer of ParamKey(%d) failed with hdi code %d", key, res);
        return TranslateRets(res);
    }
    if (sizeof(T) != param.size) {
        MEDIA_LOG_E("ParamKey(%d) value size:%d not match %zu", key, param.size, sizeof(T));
        return Status::ERROR_MISMATCHED_TYPE;
    }
    T* t = reinterpret_cast<T*>(param.val);
    U u;
    if (Translates(*t, u)) {
        return Status::ERROR_MISMATCHED_TYPE;
    }
    pluginValue = u;
    return Status::OK;
}

static void UpdateDefRank(CodecPluginDef& def, const HCodec& hCodec, const CodecCapbility& codecCap)
{
    def.rank = hCodec.codecRank;
    if (!codecCap.isSoftwareCodec) {
        // todo shall we improve the rank in order to prefer hardware codec ??
        def.rank += 10;
    }
}

int32_t OnEventWrapper(UINTPTR userData, EventType event, uint32_t length, char eventData[])
{
    if (userData) {
        auto ptr = reinterpret_cast<CodecAdapter*>(userData);
        return ptr->OnEvent(event, length, eventData);
    }
    return 0;
}
int32_t InputBufferAvailableWrapper(UINTPTR userData, CodecInputInfo *inBuf)
{
    if (userData) {
        auto ptr = reinterpret_cast<CodecAdapter*>(userData);
        return ptr->InputBufferAvailable(inBuf);
    }
    return 0;
}
int32_t OutputBufferAvailableWrapper(UINTPTR userData, CodecOutputInfo *outBuf)
{
    if (userData) {
        auto ptr = reinterpret_cast<CodecAdapter*>(userData);
        return ptr->OutputBufferAvailable(outBuf);
    }
    return 0;
}

// register
Status RegisterOneCodecStore(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg, const std::string& storeName,
                             const HCodec* hCodec)
{
    if (hCodec == nullptr) {
        MEDIA_LOG_E("codec store %s has no valid hcodec", storeName.c_str());
        return Status::ERROR_INVALID_DATA;
    }
    std::dynamic_pointer_cast<OHOS::Media::Plugin::PackageRegister>(reg)->AddPackage(
            {hCodec->codecInfVersion, storeName, hCodec->codecLicense});
    if (!hCodec->Init || !hCodec->EnumerateCapability) {
        MEDIA_LOG_E("code store plugin %s has no Init or EnumerateCapability functions", storeName.c_str());
        return Status::ERROR_INVALID_DATA;
    }
    auto ret = hCodec->Init();
    if (ret != 0) {
        MEDIA_LOG_E("codec plugin store %s init error", storeName.c_str());
        return TranslateRets(ret);
    }
    int index = 0;
    CodecCapbility capability;
    while(hCodec->EnumerateCapability(index++, &capability) == 0) {
        CodecPluginDef definition;
        if (TranslateCapToPluginDef(capability, definition, storeName)) {
            UpdateDefRank(definition, *hCodec, capability);
            if (reg->AddPlugin(definition) != Status::OK) {
                MEDIA_LOG_E("add plugin %s failed", definition.name.c_str());
            } else {
                // store the hcodec into map
                auto tmp = std::make_shared<HCodecWrapper>();
                tmp->hCodec_ = std::make_shared<HCodec>(*hCodec);
                g_PluginCodecMap[definition.name] = tmp;
                g_CodecStoreMap.insert({storeName, definition.name});
            }
        } else {
            MEDIA_LOG_E("failed to translate capability to plugin def");
        }
    }
    if (hCodec->Deinit) {
        if (hCodec->Deinit() != 0) {
            MEDIA_LOG_W("codec store %s deinit failed", storeName.c_str());
        }
    }
    return Status::OK;
}

void UnRegisterOneCodecStore(const std::string& storeName)
{
    auto ite = g_CodecStoreMap.equal_range(storeName);
    if (ite.first != std::end(g_CodecStoreMap)) {
        for (auto ptr = ite.first; ptr != ite.second; ptr++) {
            g_PluginCodecMap.erase(ptr->second);
        }
        g_CodecStoreMap.erase(ite.first, ite.second);
    }
}

// codec adapter impl

CodecAdapter::CodecAdapter(std::string name) : CodecPlugin(std::forward<std::string>(name))
{
    using namespace std::placeholders;
    callback_.OnEvent = OnEventWrapper;
    callback_.InputBufferAvailable = InputBufferAvailableWrapper;
    callback_.OutputBufferAvailable = OutputBufferAvailableWrapper;
    size_t codecBufferInfoSize = sizeof(CodecBufferInfo);
    auto inputTmp = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[codecBufferInfoSize],
                                          std::default_delete<uint8_t[]>());
    if (inputTmp == nullptr) {
        MEDIA_LOG_E("ERROR_NO_MEMORY WHILE INIT cacheCodecBufferInfo_");
    }
    cacheCodecBufferInfo_.swap(inputTmp);
}

Plugin::Status CodecAdapter::Init()
{
    if (g_PluginCodecMap.count(pluginName_) == 0) {
        MEDIA_LOG_W("cannot find codec with name %s", pluginName_.c_str());
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    auto wrapper = g_PluginCodecMap[pluginName_];
    hCodec_ = wrapper->hCodec_;
    {
        OSAL::ScopedLock lock(wrapper->hCodecStubMutex_);
        auto tmp = wrapper->hCodecStub_.lock();
        if (tmp != nullptr) {
            stub_ = tmp;
        } else {
            stub_ = std::make_shared<HCodecStub>(hCodec_);
            Status ret;
            ret = TranslateRets(stub_->Init());
            if (ret == Status::OK) {
                wrapper->hCodecStub_ = stub_;
            } else {
                return ret;
            }
        }
    }
    ReleaseCodecHandle();
    // create codec
    return CreateCodecHandle();
}

void CodecAdapter::ReleaseCodecHandle()
{
    {
//        OSAL::ScopedLock lock(handleMutex_);
        if (handle_) {
            if (hCodec_->SetCallback) {
                hCodec_->SetCallback(handle_, nullptr, 0);
            }
            if (hCodec_->Destroy) {
                auto ret = hCodec_->Destroy(handle_);
                if (ret != 0) {
                    MEDIA_LOG_E("release codec handle %p failed with hdi code %d", handle_, ret);
                }
            }
            handle_ = nullptr;
        }
    }
}
Status CodecAdapter::CreateCodecHandle()
{
    if (!hCodec_->Create) {
        MEDIA_LOG_E("create codec handle error since we have no Creator");
        return Status::ERROR_WRONG_STATE;
    }
    auto firstDotPos = pluginName_.find_first_of('.');
    if (firstDotPos == std::string::npos) {
        MEDIA_LOG_E("create codec handle error with plugin name %s, which is wrong format", pluginName_.c_str());
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    std::string codecName = pluginName_.substr(firstDotPos + 1);
    int32_t res;
    {
//        OSAL::ScopedLock lock(handleMutex_);
        res = hCodec_->Create(codecName.c_str(), param_, 0, &handle_);
        if (res == CODEC_SUCCESS && hCodec_->SetCallback) {
            hCodec_->SetCallback(handle_, &callback_, reinterpret_cast<UINTPTR>(this));
        }
    }
    if (res != CODEC_SUCCESS) {
        MEDIA_LOG_E("create codec handle error with hdi code %d", res);
    }
    return TranslateRets(res);
}

Plugin::Status CodecAdapter::Deinit()
{
    ReleaseCodecHandle();
    if (stub_) {
        stub_.reset();
    }
    return Status::OK;
}

Plugin::Status CodecAdapter::Prepare()
{
    return Status::OK;
}

Plugin::Status CodecAdapter::Start()
{
    int32_t res = CODEC_ERR_INVALID_OP;
    {
//        OSAL::ScopedLock lock(handleMutex_);
        if (handle_ && hCodec_->Start) {
            res = hCodec_->Start(handle_);
        }
    }
    return TranslateRets(res);
}

Plugin::Status CodecAdapter::Stop()
{
    int32_t res = CODEC_ERR_INVALID_OP;
    {
//        OSAL::ScopedLock lock(handleMutex_);
        if (handle_ && hCodec_->Stop) {
            res =hCodec_->Stop(handle_);
        }
    }
    return TranslateRets(res);
}

bool CodecAdapter::IsParameterSupported(Plugin::Tag tag)
{
    return false;
}

int32_t CodecAdapter::GetParameterWrapper(Param& param)
{
    int32_t ret = CODEC_ERR_INVALID_OP;
    {
//        OSAL::ScopedLock lock(handleMutex_);
        if (handle_ && hCodec_->GetParameter) {
            ret = hCodec_->GetParameter(handle_, &param, 1);
        }
    }
    return ret;
}
int32_t CodecAdapter::SetParameterWrapper(const Param& param)
{
    int32_t ret = CODEC_ERR_INVALID_OP;
    {
//        OSAL::ScopedLock lock(handleMutex_);
        if (handle_ && hCodec_->SetParameter) {
            ret = hCodec_->SetParameter(handle_, &param, 1);
        }
    }
    return ret;
}

Plugin::Status CodecAdapter::GetParameter(Plugin::Tag tag, ValueType &value)
{
    for (const auto& item : g_paramTagMap) {
        if (std::get<1>(item) == tag) {
            return std::get<3>(item)(tag,
                    std::bind(&CodecAdapter::GetParameterWrapper, this, std::placeholders::_1), value);
        }
    }
    return Status::ERROR_MISMATCHED_TYPE;
}

Plugin::Status CodecAdapter::SetParameter(Plugin::Tag tag, const ValueType &value)
{
    for (const auto& item : g_paramTagMap) {
        if (std::get<1>(item) == tag) {
            return std::get<2>(item)(tag, value,
                    std::bind(&CodecAdapter::SetParameterWrapper, this, std::placeholders::_1));
        }
    }
    return Status::ERROR_MISMATCHED_TYPE;
}

std::shared_ptr<Plugin::Allocator> CodecAdapter::GetAllocator()
{
    return nullptr;
}

Plugin::Status CodecAdapter::SetCallback(Callback* cb)
{
    return Status::ERROR_UNIMPLEMENTED;
}

static uint32_t Translate2HCodecBufferFlagSet(uint64_t pluginFlags)
{
    uint32_t ret = 0;
    for (const auto& pair : g_bufferFlagMap) {
        if (pair.second & pluginFlags) {
            ret |= pair.first;
        }
    }
    return ret;
}

static uint64_t Translate2PluginBufferFlagSet(uint32_t hCodecFlags)
{
    uint64_t ret = 0;
    for (const auto& pair : g_bufferFlagMap) {
        if (pair.first & hCodecFlags) {
            ret |= pair.second;
        }
    }
    return ret;
}

static bool PatchBufferWithIoInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer, const CodecInputInfo& inInfo)
{
    if (pluginBuffer->GetMemoryCount() != inInfo.bufferCnt) {
        MEDIA_LOG_W("cannot apply path when size of buffer and info are not matched");
        return false;
    }
    pluginBuffer->flag = Translate2PluginBufferFlagSet(inInfo.flag);
    pluginBuffer->pts = inInfo.timeStamp;
    for (uint32_t cnt = 0; cnt < pluginBuffer->GetMemoryCount(); cnt++) {
        auto tmp = inInfo.buffers;
        if (tmp->type != BUFFER_TYPE_VIRTUAL) {
            MEDIA_LOG_E("only support virtual memory buffer");
            return false;
        }
        pluginBuffer->GetMemory(cnt)->Patch(tmp->offset, tmp->length);
    }
    return true;
}

static bool PatchBufferWithIoInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer, const CodecOutputInfo& outInfo)
{
    if (pluginBuffer->GetMemoryCount() != outInfo.bufferCnt) {
        MEDIA_LOG_W("cannot apply path when size of buffer and info are not matched");
        return false;
    }
    pluginBuffer->flag = Translate2PluginBufferFlagSet(outInfo.flag);
    pluginBuffer->pts = outInfo.timeStamp;
    for (uint32_t cnt = 0; cnt < pluginBuffer->GetMemoryCount(); cnt++) {
        auto tmp = outInfo.buffers;
        if (tmp->type != BUFFER_TYPE_VIRTUAL) {
            MEDIA_LOG_E("only support virtual memory buffer");
            return false;
        }
        pluginBuffer->GetMemory(cnt)->Patch(tmp->offset, tmp->length);
    }
    return true;
}

Status CodecAdapter::QueueInputBuffer(const std::shared_ptr<Plugin::Buffer> &inputBuffer, int32_t timeoutMs)
{
    // todo shall we keep input buffer inside in case of releasing?
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("empty input buffer without eos flag");
        return Status::ERROR_INVALID_DATA;
    }
    auto res = UpdateCodecInInfo(cacheInputIoInfo_, cacheInputIoInfoSize_, inputBuffer);
    if (res != Status::OK) {
        return res;
    }
    auto info = reinterpret_cast<CodecInputInfo*>(cacheInputIoInfo_.get());
    TransBuffer2CodecInputInfo(inputBuffer, info, false);
    int32_t ret = CODEC_ERR_INVALID_OP;
    {
        if (handle_ && hCodec_->QueueInput) {
            ret = hCodec_->QueueInput(handle_, info, timeoutMs);
        }
    }
    if (ret == CODEC_SUCCESS) {
        // todo we should keep output buffer inside in case of releasing?
//        bufferMap_.Insert(reinterpret_cast<uint8_t *>(info->buffer[0].buf), inputBuffer);
    }
    return TranslateRets(ret);
}

Status CodecAdapter::DequeueInputBuffer(std::shared_ptr<Plugin::Buffer> &inputBuffer, int32_t timeoutMs)
{
    int32_t ret = CODEC_ERR_INVALID_OP;
    // todo should fix this
    CodecInputInfo ioInfo;
    {
        if (handle_ && hCodec_->DequeInput) {
            // todo how to allocate memory for ioinfo when buffer cnt is unknown
            ret = hCodec_->DequeInput(handle_, timeoutMs, &ioInfo);
        }
    }
    if (ret == CODEC_SUCCESS) {
        return FindThenPatchInBuffer(inputBuffer, &ioInfo);
    }
    return TranslateRets(ret);
}

Status CodecAdapter::QueueOutputBuffer(const std::shared_ptr<Plugin::Buffer> &outputBuffers, int32_t timeoutMs)
{
    if (outputBuffers == nullptr || outputBuffers->IsEmpty()) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    auto res = UpdateCodecOutInfo(cacheQueueOutputIoInfo_, cacheQueueOutputIoInfoSize_, outputBuffers);
    if (res != Status::OK) {
        return res;
    }
    UpdateCodecOutInfo(cacheDequeueOutputIoInfo_, cacheDequeueOutputIoInfoSize_, outputBuffers);
    auto info = reinterpret_cast<CodecOutputInfo*>(cacheQueueOutputIoInfo_.get());
    TransBuffer2CodecOutputInfo(outputBuffers, info, true);
    int32_t ret = CODEC_ERR_INVALID_OP;
    {
        if (handle_ && hCodec_->QueueOutput) {
            ret = hCodec_->QueueOutput(handle_, info, timeoutMs, -1);
        }
    }
    if (ret == CODEC_SUCCESS) {
        // todo we should keep output buffer inside in case of releasing?
        bufferMap_.Insert(reinterpret_cast<uint8_t *>(info->buffers->buf), outputBuffers);
    }
    return SendOutputBuffer();
}

Status CodecAdapter::SendOutputBuffer()
{
    std::shared_ptr<Plugin::Buffer> outputBuffers = nullptr;
    int32_t timeoutMs = 0;
    Status status = Status::OK;
    int32_t ret = CODEC_ERR_INVALID_OP;
    auto ioInfo = reinterpret_cast<CodecOutputInfo *>(cacheQueueOutputIoInfo_.get());
    {
        if (handle_ && hCodec_->DequeueOutput) {
            // todo how to allocate memory for ioinfo when buffer cnt is unknown
            ret = hCodec_->DequeueOutput(handle_, timeoutMs, nullptr, ioInfo);
        }
    }
    if (ret == CODEC_SUCCESS) {
        status = FindThenPatchOutBuffer(outputBuffers, ioInfo);
        pluginDataCallback_->OnOutputBufferDone(outputBuffers);
        return status;
    }
    return TranslateRets(ret);
}

Status CodecAdapter::Flush()
{
    int32_t ret = CODEC_ERR_INVALID_OP;
    {
        if (handle_ && hCodec_->Flush) {
            ret = hCodec_->Flush(handle_, ALL_TYPE);
        } else {
            ret = CODEC_SUCCESS;
        }
    }
    return TranslateRets(ret);
}

Status CodecAdapter::SetDataCallback(DataCallback* dataCallback)
{
    pluginDataCallback_ = dataCallback;
    return Status::OK;
}

int32_t CodecAdapter::OnEvent(EventType event, uint32_t length, char *eventData)
{
    return 0;
}

int32_t CodecAdapter::InputBufferAvailable(CodecInputInfo *inBuf)
{
    if (inBuf == nullptr) {
        return CODEC_ERR_INVALID_OP;
    }
    if (pluginDataCallback_) {
        std::shared_ptr<Plugin::Buffer> inputBuffer;
        if (FindThenPatchInBuffer(inputBuffer, inBuf) == Status::OK) {
            pluginDataCallback_->OnInputBufferDone(inputBuffer);
        } else {
            return CODEC_ERR_UNKNOWN;
        }
    }
    return CODEC_SUCCESS;
}

int32_t CodecAdapter::OutputBufferAvailable(CodecOutputInfo *outBuf)
{
    if (outBuf == nullptr) {
        return CODEC_ERR_INVALID_OP;
    }
    if (pluginDataCallback_) {
        std::shared_ptr<Plugin::Buffer> outputBuffer;
        if (FindThenPatchOutBuffer(outputBuffer, outBuf) == Status::OK) {
            pluginDataCallback_->OnOutputBufferDone(outputBuffer);
        } else {
            return CODEC_ERR_UNKNOWN;
        }
    }
    return CODEC_SUCCESS;
}

Status CodecAdapter::UpdateCodecInInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& inInfoSize,
                                       const std::shared_ptr<Buffer>& buffer)
{
    size_t codecIoInfoSize = sizeof(CodecInputInfo) + buffer->GetMemoryCount() * sizeof(CodecBufferInfo);
    if (codecIoInfoSize > inInfoSize) {
        auto tmp = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[codecIoInfoSize],
                                              std::default_delete<uint8_t[]>());
        if (tmp == nullptr) {
            return Status::ERROR_NO_MEMORY;
        }
        cacheInfo.swap(tmp);
        inInfoSize = codecIoInfoSize;
    }
    return Status::OK;
}

Status CodecAdapter::UpdateCodecOutInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& outInfoSize,
                                       const std::shared_ptr<Buffer>& buffer)
{
    size_t codecIoInfoSize = sizeof(CodecOutputInfo) + buffer->GetMemoryCount() * sizeof(CodecBufferInfo);
    if (codecIoInfoSize > outInfoSize) {
        auto tmp = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[codecIoInfoSize],
                                              std::default_delete<uint8_t[]>());
        if (tmp == nullptr) {
            return Status::ERROR_NO_MEMORY;
        }
        cacheInfo.swap(tmp);
        outInfoSize = codecIoInfoSize;
    }
    return Status::OK;
}

// inputInfo must be large enough to storage plugin buffer infos
void CodecAdapter::TransBuffer2CodecInputInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer,
                                              CodecInputInfo* inputInfo,
                                              bool clearBuffer)
{
    inputInfo->flag = Translate2HCodecBufferFlagSet(pluginBuffer->flag);
    inputInfo->timeStamp = pluginBuffer->pts;
    inputInfo->bufferCnt = pluginBuffer->GetMemoryCount();
    uint8_t * ptr;
    size_t offset;
    size_t length;
    size_t capability;
    for (int cnt = 0; cnt < pluginBuffer->GetMemoryCount(); cnt++) {
        auto mem = pluginBuffer->GetMemory(cnt);
        if (clearBuffer) {
            mem->Reset();
        }
        mem->Extract(&ptr, offset, length, capability);
        inputInfo->buffers = UpdateCodecBufferInfo(ptr, offset, length, capability);
    }
}

// outputInfo must be large enough to storage plugin buffer infos
void CodecAdapter::TransBuffer2CodecOutputInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer,
                                               CodecOutputInfo* outputInfo,
                                               bool clearBuffer = false)
{
    outputInfo->flag = Translate2HCodecBufferFlagSet(pluginBuffer->flag);
    outputInfo->timeStamp = pluginBuffer->pts;
    outputInfo->bufferCnt = pluginBuffer->GetMemoryCount();
    uint8_t * ptr;
    size_t offset;
    size_t length;
    size_t capability;
    for (int cnt = 0; cnt < pluginBuffer->GetMemoryCount(); cnt++) {
        auto mem = pluginBuffer->GetMemory(cnt);
        if (clearBuffer) {
            mem->Reset();
        }
        mem->Extract(&ptr, offset, length, capability);
        outputInfo->buffers = UpdateCodecBufferInfo(ptr, offset, length, capability);
    }
}

CodecBufferInfo* CodecAdapter::UpdateCodecBufferInfo(uint8_t* outPtr, size_t offset, size_t length, size_t capability)
{
    auto cacheCodecBufferInfo = reinterpret_cast<CodecBufferInfo*>(cacheCodecBufferInfo_.get());
    cacheCodecBufferInfo->type = BUFFER_TYPE_VIRTUAL;
    cacheCodecBufferInfo->buf = reinterpret_cast<intptr_t>(outPtr);
    cacheCodecBufferInfo->offset = static_cast<uint32_t>(offset);
    cacheCodecBufferInfo->length = static_cast<uint32_t>(length);
    cacheCodecBufferInfo->capacity = static_cast<uint32_t>(capability);
    return cacheCodecBufferInfo;
}

Status CodecAdapter::FindThenPatchInBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const CodecInputInfo* inInfo)
{
    auto tmp = bufferMap_.Erase(reinterpret_cast<const uint8_t*>(inInfo->buffers->buf));
    if (tmp == nullptr) {
        MEDIA_LOG_W("dequeue an unknown buffer");
        return Status::ERROR_AGAIN;
    }
    if (!PatchBufferWithIoInfo(tmp, *inInfo)) {
        MEDIA_LOG_E("failed to patch plugin buffer");
        return Status::ERROR_UNKNOWN;
    }
    buffer = tmp;
    return Status::OK;
}

Status CodecAdapter::FindThenPatchOutBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const CodecOutputInfo* outInfo)
{
    auto tmp = bufferMap_.Erase(reinterpret_cast<const uint8_t*>(outInfo->buffers->buf));
    if (tmp == nullptr) {
        MEDIA_LOG_W("dequeue an unknown buffer");
        return Status::ERROR_AGAIN;
    }
    if (!PatchBufferWithIoInfo(tmp, *outInfo)) {
        MEDIA_LOG_E("failed to patch plugin buffer");
        return Status::ERROR_UNKNOWN;
    }
    buffer = tmp;
    return Status::OK;
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS