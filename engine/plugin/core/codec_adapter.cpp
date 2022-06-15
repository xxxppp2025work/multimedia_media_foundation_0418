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

#include <functional>
#include <utility>
#include "codec_adapter_params_map.h"
#include "foundation/log.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "OMX_Audio.h"
#include "OMX_Video.h"
#ifdef __cplusplus
};
#endif

namespace {
    std::shared_ptr<CodecComponentManager> g_compManager = nullptr;
    uint32_t g_compId = 0;
}

namespace OHOS {
namespace Media {
namespace Plugin {
template <typename T>
void InitParam(T& param)
{
    memset_s(&param, sizeof(param), 0x0, sizeof(param));
    param.nSize = sizeof(param);
//    param.nVersion = g_version;
}

bool TranslateCapToPluginDef(const CodecCompCapability& capability, CodecPluginDef& def, const std::string& packageName);

/**
 * translate type T into type U
 *
 * @tparam T
 * @tparam U
 * @return success to translate
 */
template<typename T,typename U,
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

/**
 * Translate tag to param::key and then consume param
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
                                 const std::function<int32_t(uint32_t index, int8_t* paramStruct, uint32_t paramStructLen)>& paramConsumer);


/**
 * Produce param and then translate to tag
 *
 * @tparam T param type
 * @tparam U tag type
 * @param key
 * @param param
 * @param tagConsumer
 * @return
 */
template <typename T, typename U>
Status ProduceThenTranslateTag(Tag tag, const std::function<int32_t(uint32_t paramIndex, int8_t* paramStruct, uint32_t paramStructLen)>& paramProducer,
                               Plugin::ValueType& pluginValue);

using TranslateThenConsumeParamFunc =
        std::function<Status(Tag, const Plugin::ValueType&, const std::function<int32_t(uint32_t index, int8_t* paramStruct, uint32_t paramStructLen)>& paramConsumer)>;
using ProduceThenTranslateTagFunc =
        std::function<Status(Tag, const std::function<int32_t(uint32_t paramIndex, int8_t* paramStruct, uint32_t paramStructLen)>&, Plugin::ValueType&)>;

// OMX_INDEXTYPE: indexes of parameter types, Definition in OMX_Index.h
const static std::tuple<::OMX_INDEXTYPE, Tag, TranslateThenConsumeParamFunc, ProduceThenTranslateTagFunc>
    g_paramTagMap[] = {
        {::OMX_INDEXTYPE::OMX_IndexParamVideoBitrate, Tag::MEDIA_CODEC_CONFIG,
         TranslateThenConsumeParam<int64_t, OMX_VIDEO_PARAM_BITRATETYPE>,
         ProduceThenTranslateTag<OMX_VIDEO_PARAM_BITRATETYPE, uint32_t>},
        {::OMX_INDEXTYPE::OMX_IndexParamAudioPcm, Tag::VIDEO_WIDTH,
         TranslateThenConsumeParam<uint32_t, OMX_AUDIO_PARAM_PCMMODETYPE>,
         ProduceThenTranslateTag<OMX_AUDIO_PARAM_PCMMODETYPE, uint32_t>},
        {::OMX_INDEXTYPE::OMX_IndexParamAudioRa, Tag::VIDEO_HEIGHT,
         TranslateThenConsumeParam<Plugin::AudioSampleFormat, OMX_AUDIO_PARAM_RATYPE>,
         ProduceThenTranslateTag<OMX_AUDIO_PARAM_RATYPE, Plugin::AudioSampleFormat>},
        {::OMX_INDEXTYPE::OMX_IndexConfigAudioChannelVolume, Tag::VIDEO_PIXEL_FORMAT,
         TranslateThenConsumeParam<uint32_t, OMX_AUDIO_CONFIG_CHANNELVOLUMETYPE>,
         ProduceThenTranslateTag<OMX_AUDIO_CONFIG_CHANNELVOLUMETYPE, uint32_t>},
        {::OMX_INDEXTYPE::OMX_IndexConfigVideoFramerate, Tag::AUDIO_SAMPLE_PER_FRAME,
         TranslateThenConsumeParam<uint32_t, OMX_CONFIG_FRAMERATETYPE>,
         ProduceThenTranslateTag<OMX_CONFIG_FRAMERATETYPE, uint32_t>},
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
bool Translates(const ::AvCodecRole& avCodecMime, std::string& mime)
{
    const static std::pair<::AvCodecRole , std::string> mimeMap[] = {
        {::AvCodecRole::MEDIA_ROLETYPE_AUDIO_MP3, OHOS::Media::MEDIA_MIME_AUDIO_MPEG},
        {::AvCodecRole::MEDIA_ROLETYPE_AUDIO_PCM, OHOS::Media::MEDIA_MIME_AUDIO_RAW},
    };
    return TranslatesByMap<::AvCodecRole, std::string>(avCodecMime, mime, mimeMap, sizeof(mimeMap) / sizeof(mimeMap[0]));
}

template<>
bool Translates(const ::CodecType& codecType, Plugin::CodecType& pluginCodecType)
{
    return TranslatesByMap(codecType, pluginCodecType, codecTypeMap, sizeof(codecTypeMap) / sizeof(codecTypeMap[0]));
}

template<>
bool Translates(const ::AudioSampleFormat& format, Plugin::AudioSampleFormat& pluginFormat)
{
    return TranslatesByMap(format, pluginFormat, g_sampleFormatMap,
                           sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const Plugin::AudioSampleFormat& pluginFormat, ::AudioSampleFormat& format)
{
    return ReverseTranslatesByMap(pluginFormat, format, g_sampleFormatMap,
                                  sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const ::AudioSampleRate& sampleRate, uint32_t& pluginRate)
{
    return TranslatesByMap(sampleRate, pluginRate, g_sampleRateMap,
                           sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const uint32_t& pluginRate, ::AudioSampleRate& sampleRate)
{
    return ReverseTranslatesByMap(pluginRate, sampleRate, g_sampleRateMap,
                                  sizeof(g_sampleRateMap) / sizeof(g_sampleRateMap[0]));
}

template<>
bool Translates(const int64_t& mediaBitRate, OMX_VIDEO_PARAM_BITRATETYPE& omxBitRate)
{
    omxBitRate.nTargetBitrate = mediaBitRate;
    return true;
}

template<>
bool Translates(const OMX_VIDEO_PARAM_BITRATETYPE& omxBitRate, int64_t& mediaBitRate)
{
    mediaBitRate = omxBitRate.nTargetBitrate;
    return true;
}

template<>
bool Translates(const int64_t& mediaBitRate, OMX_AUDIO_PARAM_PCMMODETYPE& omxAudioPcmMode)
{
    //
    return true;
}

template<>
bool Translates(const OMX_AUDIO_PARAM_PCMMODETYPE& omxAudioPcmMode, int64_t& mediaBitRate)
{
    //
    return true;
}

template <>
bool Translates(const uint32_t& hdi, uint64_t& pluginFlag)
{
    return TranslatesByMap(hdi, pluginFlag, g_bufferFlagMap, sizeof(g_bufferFlagMap) / sizeof(g_bufferFlagMap[0]));
}

template <>
bool Translates(const uint64_t& pluginFlag, uint32_t& hdi)
{
    return ReverseTranslatesByMap(pluginFlag, hdi, g_bufferFlagMap,
                                  sizeof(g_bufferFlagMap) / sizeof(g_bufferFlagMap[0]));
}

template<>
bool Translates(const ::Profile& hdiProfile, Plugin::AudioAacProfile& aacProfile)
{
    return TranslatesByMap(hdiProfile, aacProfile, g_aacProfileMap,
                           sizeof(g_aacProfileMap) / sizeof (g_aacProfileMap[0]));
}

template<>
bool Translates(const Plugin::AudioAacProfile& aacProfile, ::Profile& hdiProfile)
{
    return ReverseTranslatesByMap(aacProfile, hdiProfile, g_aacProfileMap,
                                  sizeof(g_aacProfileMap) / sizeof (g_aacProfileMap[0]));
}

Status TranslateRets(const int32_t& ret)
{
    Status status = Status::ERROR_UNKNOWN;
    TranslatesByMap(ret, status, retStatusMap, sizeof(retStatusMap) / sizeof(retStatusMap[0]));
    return status;
}

template <typename T, typename U>
Status TranslateThenConsumeParam(Tag tag, const Plugin::ValueType& pluginValue,
                                 const std::function<int32_t(uint32_t index, int8_t* paramStruct, uint32_t paramStructLen)>& paramConsumer)

{
    OMX_INDEXTYPE indexType;
    bool foundKey = false;
    for (const auto& item : g_paramTagMap) {
        if (tag == std::get<1>(item)) {
            indexType = std::get<0>(item);
            foundKey = true;
            break;
        }
    }
    if (!foundKey) {
        MEDIA_LOG_E("Tag(" PUBLIC_LOG_D32 ") has no ParamKey to match", tag);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    if (pluginValue.Type() != typeid(T)) {
        MEDIA_LOG_E("Tag(" PUBLIC_LOG_D32 ") value type mismatch", tag);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    auto t = Plugin::AnyCast<T>(pluginValue);
    U u;
    InitParam(u);
    if (!Translates<T, U>(t, u)) {
        MEDIA_LOG_E("failed to translate value of Tag(" PUBLIC_LOG_D32 ") into omx index type(" PUBLIC_LOG_D32 ") value",
                    tag, indexType);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    int8_t* paramStruct = (int8_t*)&u;
    uint32_t paramStructLen = sizeof(u);
    auto ret = paramConsumer(indexType, paramStruct, paramStructLen);
    if (ret != HDF_SUCCESS) {
        MEDIA_LOG_E("consumer " PUBLIC_LOG_D32 " failed with hdi code " PUBLIC_LOG_D32, indexType, ret);
    }
    return TranslateRets(ret);
}

template <typename T, typename U>
Status ProduceThenTranslateTag(Plugin::Tag tag,
                               const std::function<int32_t(uint32_t paramIndex, int8_t* paramStruct, uint32_t paramStructLen)>& paramProducer,
                               Plugin::ValueType& pluginValue)
{
    OMX_INDEXTYPE indexType;
    bool foundKey = false;
    for (const auto& item : g_paramTagMap) {
        if (tag == std::get<1>(item)) {
            indexType = std::get<0>(item);
            foundKey = true;
            break;
        }
    }
    if (!foundKey) {
        MEDIA_LOG_E("ParamKey(" PUBLIC_LOG_D32 ") has no tag to match", indexType);
        return Status::ERROR_MISMATCHED_TYPE;
    }
    int8_t* paramStruct;
    uint32_t paramStructLen;
    auto ret = paramProducer(indexType, paramStruct, paramStructLen);
    if (ret != HDF_SUCCESS) {
        MEDIA_LOG_E("param producer of ParamKey(" PUBLIC_LOG_D32 ") failed with hdi code " PUBLIC_LOG_D32, indexType, ret);
        return TranslateRets(ret);
    }
    T* t = reinterpret_cast<T*>(paramStruct);
    U u;
    if (Translates(*t, u)) {
        return Status::ERROR_MISMATCHED_TYPE;
    }
    pluginValue = u;
    return Status::OK;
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

void TranslateAudioPortCapSampleRates(const AudioPortCap& audioPortCap, Capability& capability)
{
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

void TranslateAudioAacProfiles(const CodecCompCapability& codecCapability, Capability& pluginCap)
{
    if (codecCapability.role != MEDIA_ROLETYPE_AUDIO_AAC) {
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
            capability.AppendFixedKey(Capability::Key::AUDIO_CHANNELS, channels[0]);
        } else {
            capability.AppendDiscreteKeys(Capability::Key::AUDIO_CHANNELS, channels);
        }
    }
}

bool TranslateAudioDecoderCap(const CodecCompCapability& compCap, CodecPluginDef& def)
{
    if (compCap.type != ::CodecType::AUDIO_DECODER) {
        return false;
    }
    Capability inPluginCap;
    Capability outPluginCap;

    // input caps
    if (!Translates(compCap.role, inPluginCap.mime)) {
        MEDIA_LOG_W("cap mime " PUBLIC_LOG_D32 " mismatched", compCap.role);
        return false;
    }
    TranslateAudioAacProfiles(compCap, inPluginCap);
    TranslateAudioPortCapSampleRates(compCap.port.audio, inPluginCap);
    TranslateAudioPortCapChannels(compCap.port.audio, inPluginCap);
    switch (compCap.role) {
        // check for mp3
        case MEDIA_ROLETYPE_AUDIO_MP3:
            inPluginCap.AppendFixedKey<uint32_t>(Capability::Key::AUDIO_MPEG_VERSION, 1)
                    .AppendIntervalKey<uint32_t>(Capability::Key::AUDIO_MPEG_LAYER, 1, 3); // 3
            break;
        default:
            break;
    }
    outPluginCap.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_RAW);
    TranslateAudioPortCapSampleFormats(compCap.port.audio, outPluginCap);

    def.inCaps.emplace_back(inPluginCap);
    def.outCaps.emplace_back(outPluginCap);
    return true;
}

bool TranslateCapability(const CodecCompCapability& compCap, CodecPluginDef& def)
{
    switch (compCap.type) {
        case ::CodecType::AUDIO_DECODER:
            // in caps
            return TranslateAudioDecoderCap(compCap, def);
        case ::CodecType::VIDEO_DECODER: {
            // Not adapted yet
            break;
        }
        case ::CodecType::AUDIO_ENCODER: {
            // Not adapted yet
            break;
        }
        case ::CodecType::VIDEO_ENCODER: {
            // Not adapted yet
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

bool TranslateCapToPluginDef(const CodecCompCapability& capability, CodecPluginDef& def, const std::string& packageName)
{
    if (!Translates(capability.type, def.codecType)) {
        MEDIA_LOG_E("codec type of plugin " PUBLIC_LOG_S "." PUBLIC_LOG_S " mismatched",
                    packageName.c_str(), capability.compName);
        return false;
    }
    if (!TranslateCapability(capability, def)) {
        MEDIA_LOG_E("codec capability of plugin " PUBLIC_LOG_S "." PUBLIC_LOG_S " translate failed",
                    packageName.c_str(), capability.compName);
        return false;
    }
    def.name = packageName + "." + capability.compName;
    def.creator = HCodecCreator;
    return true;
}

static void UpdateDefRank(CodecPluginDef& def, const CodecComponentManager& hCodec, const CodecCompCapability* codecCap)
{
    def.rank = 50;
    if (!codecCap->isSoftwareCodec) {
        // Not adapted yet: shall we improve the rank in order to prefer hardware codec ??
        def.rank += 10; // 10
    }
}

int32_t OnEventWrapper(struct CodecCallbackType *self, enum OMX_EVENTTYPE event, struct EventInfo *info)
{
    return 0;
}

int32_t EmptyBufferDoneWrapper(struct CodecCallbackType *self, int64_t appData, const struct OmxCodecBuffer *buffer)
{
    return 0;
}

int32_t FillBufferDoneWrapper(struct CodecCallbackType *self, int64_t appData, const struct OmxCodecBuffer *buffer)
{
    return 0;
}

int32_t DeinitComponent()
{
    g_codecMap.clear();
    g_allCapability.clear();
    return HDF_SUCCESS;
}

#ifdef _WIN32
struct CodecComponentManager *GetCodecComponentManager(void)
{
    return new CodecComponentManager;
}

void CodecComponentManagerRelease()
{
    delete g_compManager.get();
}
#endif

// register
Status RegisterOneCodecPackage(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                               const std::string& packageName)
{
    g_compManager = std::shared_ptr<CodecComponentManager>(GetCodecComponentManager());
    if (g_compManager == nullptr) {
        MEDIA_LOG_E("codec package " PUBLIC_LOG_S " has no valid component manager", packageName.c_str());
        return Status::ERROR_INVALID_DATA;
    }
    std::dynamic_pointer_cast<OHOS::Media::Plugin::PackageRegister>(reg)->AddPackage(
        {PLUGIN_INTERFACE_VERSION, packageName, OHOS::Media::Plugin::LicenseType::APACHE_V2});

    int32_t count = g_compManager->GetComponentNum();
    CodecCompCapability capability;
    while (count--) {
        g_compManager->GetComponentCapabilityList(&capability, count);
        CodecPluginDef definition;
        if (TranslateCapToPluginDef(capability, definition, packageName)) {
            UpdateDefRank(definition, *g_compManager, &capability);
            if (reg->AddPlugin(definition) != Status::OK) {
                MEDIA_LOG_E("add plugin " PUBLIC_LOG_S " failed", definition.name.c_str());
            }
        } else {
            MEDIA_LOG_E("failed to translate capability to plugin def");
        }
    }
    if (g_compManager->DestoryComponent) {
        if (g_compManager->DestoryComponent(g_compId) != 0) {
            MEDIA_LOG_W("codec package " PUBLIC_LOG_S " deinit failed", packageName.c_str());
        }
    }
    return Status::OK;
}

void UnRegisterOneCodecPackage(const std::string& packageName)
{
    auto ite = g_CodecPackageMap.equal_range(packageName);
    if (ite.first != std::end(g_CodecPackageMap)) {
        for (auto ptr = ite.first; ptr != ite.second; ptr++) {
            g_PluginCodecMap.erase(ptr->second);
        }
        g_CodecPackageMap.erase(ite.first, ite.second);
    }
    CodecComponentManagerRelease();
}

// codec adapter impl
CodecAdapter::CodecAdapter(std::string name) : CodecPlugin(std::forward<std::string>(name))
{
    using namespace std::placeholders;
    codecCallback_->EventHandler = OnEventWrapper;
    codecCallback_->EmptyBufferDone = EmptyBufferDoneWrapper;
    codecCallback_->FillBufferDone = FillBufferDoneWrapper;
    size_t codecBufferInfoSize = sizeof(OmxCodecBuffer);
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
        MEDIA_LOG_W("cannot find codec with name " PUBLIC_LOG_S, pluginName_.c_str());
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    auto wrapper = g_PluginCodecMap[pluginName_];
    compType_ = wrapper->compType_;
    // create codec
    return CreateCodecHandle();
}

Status CodecAdapter::CreateCodecHandle()
{
    auto firstDotPos = pluginName_.find_first_of('.');
    if (firstDotPos == std::string::npos) {
        MEDIA_LOG_E("create codec handle error with plugin name " PUBLIC_LOG_S ", which is wrong format",
                    pluginName_.c_str());
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    std::string codecName = pluginName_.substr(firstDotPos + 1);
    int64_t appData;
    int32_t appDataSize;
    struct HdfRemoteService* remote = nullptr;
    CodecCallbackType* callbacks = nullptr;
    auto codecCompType = compType_.get();
    int32_t ret = g_compManager->CreateComponent(&codecCompType, &g_compId, const_cast<char*>(codecName.c_str()),
                                                 appData, callbacks);
    if (ret != HDF_SUCCESS) {
        MEDIA_LOG_E("create codec handle error with hdi code " PUBLIC_LOG_D32, ret);
    }
    return TranslateRets(ret);
}

Plugin::Status CodecAdapter::Deinit()
{
    if (g_compManager) {
        auto ret = g_compManager->DestoryComponent(g_compId);
        if (ret != HDF_SUCCESS) {
            MEDIA_LOG_E("destroy component " PUBLIC_LOG_P "failed with hdiComponent " PUBLIC_LOG_D32, compType_.get(), ret);
        }
    }
    compType_ = nullptr;
    return Status::OK;
}

Plugin::Status CodecAdapter::Prepare()
{
    return Status::OK;
}

Plugin::Status CodecAdapter::Start()
{
    int32_t ret = HDF_ERR_INVALID_PARAM;
    if (compType_ && compType_->SendCommand) {
        ret = compType_->SendCommand(compType_.get(), OMX_CommandStateSet, OMX_StateExecuting, nullptr, 0);
    }
    return TranslateRets(ret);
}

Plugin::Status CodecAdapter::Stop()
{
    int32_t ret = HDF_ERR_INVALID_PARAM;
    if (compType_ && compType_->SendCommand) {
        ret = compType_->SendCommand(compType_.get(), OMX_CommandStateSet, OMX_StatePause, nullptr, 0);
    }
    return TranslateRets(ret);
}

int32_t CodecAdapter::GetParameterWrapper(uint32_t paramIndex, int8_t* paramStruct, uint32_t paramStructLen)
{
    int32_t ret = HDF_ERR_INVALID_PARAM;
    if (compType_ && compType_->GetParameter) {
        ret = compType_->GetParameter(compType_.get(), paramIndex, paramStruct, paramStructLen);
    }
    return ret;
}

Plugin::Status CodecAdapter::GetParameter(Plugin::Tag tag, ValueType &value)
{
    for (const auto& item : g_paramTagMap) {
        if (std::get<1>(item) == tag) {
            return std::get<3>(item)(tag,
                std::bind(&CodecAdapter::GetParameterWrapper, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3), value);
        }
    }
    return Status::ERROR_MISMATCHED_TYPE;
}

int32_t CodecAdapter::SetParameterWrapper(uint32_t index, int8_t* paramStruct, uint32_t paramStructLen)
{
    int32_t ret = HDF_ERR_INVALID_PARAM;
    if (compType_ && compType_->SetParameter) {
        ret = compType_->SetParameter(compType_.get(), index, paramStruct, paramStructLen);
    }
    return ret;
}

Plugin::Status CodecAdapter::SetParameter(Plugin::Tag tag, const ValueType &value)
{
    for (const auto& item : g_paramTagMap) {
        if (std::get<1>(item) == tag) {
            return std::get<2>(item)(tag, value,
                    std::bind(&CodecAdapter::SetParameterWrapper, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3));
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
    return Status::OK;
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

static bool PatchBufferWithIoInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer, const OmxCodecBuffer& inInfo)
{
    if (pluginBuffer->GetMemoryCount() != inInfo.allocLen) {
        MEDIA_LOG_W("cannot apply path when size of buffer and info are not matched");
        return false;
    }
    pluginBuffer->flag = Translate2PluginBufferFlagSet(inInfo.flag);
    pluginBuffer->pts = inInfo.pts;
    if (inInfo.bufferType != CODEC_BUFFER_TYPE_VIRTUAL_ADDR) {
        MEDIA_LOG_E("only support virtual memory buffer");
        return false;
    }
    for (uint32_t cnt = 0; cnt < pluginBuffer->GetMemoryCount(); cnt++) {
        auto tmp = inInfo.buffer;
        pluginBuffer->GetMemory(cnt)->Patch(inInfo.offset, inInfo.filledLen);
    }
    return true;
}

// ioinfo must be large enough to storage plugin buffer infos
static void TransBuffer2CodecIoInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer, OmxCodecBuffer* ioInfo,
                                    bool clearBuffer = false)
{
    ioInfo->flag = Translate2HCodecBufferFlagSet(pluginBuffer->flag);
    ioInfo->pts = pluginBuffer->pts;
//    ioInfo->bufferCnt = pluginBuffer->GetMemoryCount();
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
        ioInfo->bufferType = CODEC_BUFFER_TYPE_VIRTUAL_ADDR;
        ioInfo->buffer = ptr;
        ioInfo->offset = static_cast<uint32_t>(offset);
        ioInfo->bufferLen = static_cast<uint32_t>(length);
        ioInfo->allocLen = static_cast<uint32_t>(capability);
    }
}

Status CodecAdapter::QueueInputBuffer(const std::shared_ptr<Plugin::Buffer> &inputBuffer, int32_t timeoutMs)
{
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("empty input buffer without eos flag");
        return Status::ERROR_INVALID_DATA;
    }
    auto res = UpdateCodecIoInfo(cacheInputIoInfo_, cacheInputIoInfoSize_, inputBuffer);
    if (res != Status::OK) {
        return res;
    }
    auto info = reinterpret_cast<OmxCodecBuffer*>(cacheInputIoInfo_.get());
    TransBuffer2CodecIoInfo(inputBuffer, info, false);
    int32_t ret = HDF_ERR_INVALID_PARAM;
    {
        if (compType_ && compType_->EmptyThisBuffer) {
            ret = compType_->EmptyThisBuffer(compType_.get(), info);
        }
    }
    if (ret == HDF_SUCCESS) {
        // Not adapted yet: we should keep output buffer inside in case of releasing?
    }
    return TranslateRets(ret);
}

Status CodecAdapter::QueueOutputBuffer(const std::shared_ptr<Plugin::Buffer> &outputBuffers, int32_t timeoutMs)
{
    if (outputBuffers == nullptr || outputBuffers->IsEmpty()) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    auto res = UpdateCodecIoInfo(cacheQueueOutputIoInfo_, cacheQueueOutputIoInfoSize_, outputBuffers);
    if (res != Status::OK) {
        return res;
    }
    UpdateCodecIoInfo(cacheDequeueOutputIoInfo_, cacheDequeueOutputIoInfoSize_, outputBuffers);
    auto info = reinterpret_cast<OmxCodecBuffer*>(cacheQueueOutputIoInfo_.get());
    TransBuffer2CodecIoInfo(outputBuffers, info, true);
    int32_t ret = HDF_ERR_INVALID_PARAM;
    {
        if (compType_ && compType_->FillThisBuffer) {
            ret = compType_->FillThisBuffer(compType_.get(), info);
        }
    }
    if (ret == HDF_SUCCESS) {
        // Not adapted yet: we should keep output buffer inside in case of releasing?
        bufferMap_.Insert(reinterpret_cast<uint8_t *>(info->buffer), outputBuffers);
    }
    return SendOutputBuffer();
}

Status CodecAdapter::SendOutputBuffer()
{
    std::shared_ptr<Plugin::Buffer> outputBuffers = nullptr;
    int32_t timeoutMs = 0;
    Status status = Status::OK;
    int32_t ret = HDF_ERR_INVALID_PARAM;
    auto ioInfo = reinterpret_cast<OmxCodecBuffer*>(cacheQueueOutputIoInfo_.get());
    {
        if (codecCallback_ && codecCallback_->FillBufferDone) {
            ret = codecCallback_->FillBufferDone(codecCallback_.get(), 0, ioInfo);
        }
    }
    if (ret == HDF_SUCCESS) {
        status = FindThenPatchBuffer(outputBuffers, ioInfo);
        pluginDataCallback_->OnOutputBufferDone(outputBuffers);
        return status;
    }
    return TranslateRets(ret);
}

Status CodecAdapter::Flush()
{
    int32_t ret = HDF_ERR_INVALID_PARAM;
    {
        if (compType_ && compType_->SendCommand) {
//            ret = compType_->SendCommand(compType_, OMX_CommandFlush, , nullptr, 0);
        } else {
            ret = HDF_SUCCESS;
        }
    }
    return TranslateRets(ret);
}

Status CodecAdapter::SetDataCallback(DataCallback* dataCallback)
{
    pluginDataCallback_ = dataCallback;
    return Status::OK;
}

int32_t CodecAdapter::InputBufferAvailable(OmxCodecBuffer *inBuf)
{
    if (inBuf == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    if (pluginDataCallback_) {
        std::shared_ptr<Plugin::Buffer> inputBuffer;
        if (FindThenPatchBuffer(inputBuffer, inBuf) == Status::OK) {
            pluginDataCallback_->OnInputBufferDone(inputBuffer);
        } else {
            return HDF_ERR_INVALID_PARAM;
        }
    }
    return HDF_SUCCESS;
}

int32_t CodecAdapter::OutputBufferAvailable(OmxCodecBuffer *outBuf)
{
    if (outBuf == nullptr) {
        return HDF_ERR_INVALID_PARAM;
    }
    if (pluginDataCallback_) {
        std::shared_ptr<Plugin::Buffer> outputBuffer;
        if (FindThenPatchBuffer(outputBuffer, outBuf) == Status::OK) {
            pluginDataCallback_->OnOutputBufferDone(outputBuffer);
        } else {
            return HDF_ERR_INVALID_PARAM;
        }
    }
    return HDF_SUCCESS;
}

Status CodecAdapter::UpdateCodecIoInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& ioInfoSize,
                                       const std::shared_ptr<Buffer>& buffer)
{
    size_t codecIoInfoSize = buffer->GetMemoryCount() * sizeof(OmxCodecBuffer);
    if (codecIoInfoSize > ioInfoSize) {
        auto tmp = std::unique_ptr<uint8_t[]>(new (std::nothrow) uint8_t[codecIoInfoSize],
                                              std::default_delete<uint8_t[]>());
        if (tmp == nullptr) {
            return Status::ERROR_NO_MEMORY;
        }
        cacheInfo.swap(tmp);
        ioInfoSize = codecIoInfoSize;
    }
    return Status::OK;
}

Status CodecAdapter::FindThenPatchBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const OmxCodecBuffer* outInfo)
{
    auto tmp = bufferMap_.Erase(reinterpret_cast<const uint8_t*>(outInfo->buffer));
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