/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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
#if defined(VIDEO_SUPPORT)
#ifndef HISTREAMER_PLUGIN_HDI_CODEC_MANAGER_H
#define HISTREAMER_PLUGIN_HDI_CODEC_MANAGER_H
#include "avcodec_info.h"
#include "plugin/interface/codec_plugin.h"
#include "v1_0/codec_types.h"
#include "v1_0/icodec_callback.h"
#include "v1_0/icodec_component.h"
#include "v1_0/icodec_component_manager.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
using namespace OHOS::HDI::Codec::V1_0;
struct CodecCapability {
    PluginType pluginType;    ///< plugin type, For details, @see PluginType.
    std::string pluginMime;   ///< plugin mime
    std::string name;         ///< plugin name
    CapabilitySet inCaps{};   ///< Plug-in input capability, For details, @see Capability.
    CapabilitySet outCaps{};  ///< Plug-in output capability, For details, @see Capability.
};
class HdiCodecManager {
public:
    static HdiCodecManager& GetInstance();
    ~HdiCodecManager() ;

    int32_t CreateComponent(sptr<ICodecComponent>& component, uint32_t& componentId,
                            const std::string& compName, int64_t appData, const sptr<ICodecCallback>& callbacks);
    int32_t DestroyComponent(sptr<ICodecComponent>& component, uint32_t id);

    Status RegisterCodecPlugins(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg);
    Status UnRegisterCodecPlugins();
private:
    HdiCodecManager();
    void Init();
    void Reset();
    void AddHdiCap(const CodecCompCapability& hdiCap);
    void InitCaps();
    static std::vector<VideoPixelFormat> GetCodecFormats(const CodecVideoPortCap& port);
    static std::string GetCodecMime(const AvCodecRole& role);
    static PluginType GetCodecType(const CodecType& hdiType);

    sptr<ICodecComponentManager> mgr_ {nullptr};
    std::vector<CodecCapability> codecCapabilitys_;
};
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_HDI_CODEC_MANAGER_H
#endif