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

#ifndef HISTREAMER_PLUGIN_CODEC_PORT_H
#define HISTREAMER_PLUGIN_CODEC_PORT_H
#include "codec_component_if.h"
#include "codec_omx_ext.h"
#include "foundation/osal/thread/condition_variable.h"
#include "foundation/osal/thread/mutex.h"
#include "plugin/common/hdi_port_param.h"
#include "plugin/common/plugin_types.h"
#include "plugin/common/plugin_meta.h"
#include "OMX_Component.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
class CodecPort {
public:
    CodecPort(CodecComponentType* component, uint32_t portIndex, const CompVerInfo& verInfo);
    ~CodecPort() = default;
    Status Config(Meta& meta);
    Status QueryParam(HdiPortParam& portInfo);
private:
    int32_t ConfigPortDefine(uint32_t width, uint32_t height, uint32_t nStride, OMX_COLOR_FORMATTYPE formatType);
    void setParmValue(OMX_PARAM_PORTDEFINITIONTYPE &param, uint32_t width, uint32_t height, uint32_t stride);
    void ConfigPortFormatType(uint32_t frameRate, OMX_VIDEO_CODINGTYPE codingType);
    void CheckAndUseBufferHandle();
    void SetFrameRate(uint32_t frameRate);
    CodecComponentType* codecComp_ {nullptr};
    OMX_PARAM_PORTDEFINITIONTYPE portDef_ {};
    UseBufferType bufferType_ {};
    uint32_t portIndex_ {};
    CodecEnableNativeBufferParams nativeBufferParams_ {};
    CompVerInfo verInfo_ {};
};
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CODEC_PORT_H
#endif