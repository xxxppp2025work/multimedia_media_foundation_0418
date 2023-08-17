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
#include "codec_manager.h"
#include <unordered_map>
#include "avcodec_info.h"
#include "codec_component_manager.h"
//#include "codec_callback_type_stub.h"
//#include "codec_omx_ext.h"
#include "OMX_Core.h"
#include "codec_utils.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {

class HdiCodecManager/* : public CodecManager*/ {
public:
    static HdiCodecManager& GetInstance();
    ~HdiCodecManager() ;

    int32_t CreateComponent(OHOS::sptr<ICodecComponent>& component, uint32_t& id,
                                    const std::string& name,const int64_t & appData,
                                    const OHOS::sptr<ICodecCallback>& callbacks);

    int32_t DestroyComponent(OHOS::sptr<ICodecComponent>& component, uint32_t id);

    Status RegisterCodecPlugins(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg) ;
    Status UnRegisterCodecPlugins() ;
private:
    HdiCodecManager();
    void Init();
    void Reset();
    void AddHdiCap(const OHOS::HDI::Codec::V1_0::CodecCompCapability& hdiCap);
    void InitCaps();
    static std::vector<VideoPixelFormat> GetCodecFormats(const OHOS::HDI::Codec::V1_0::CodecVideoPortCap& port);
    static std::string GetCodecMime(const OHOS::HDI::Codec::V1_0::AvCodecRole& role);
    static PluginType GetCodecType(const OHOS::HDI::Codec::V1_0::CodecType& hdiType);

    OHOS::sptr<ICodecComponentManager> mgr_;
    std::vector<CodecCapability> codecCapabilitys_;
};
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_HDI_CODEC_MANAGER_H
#endif