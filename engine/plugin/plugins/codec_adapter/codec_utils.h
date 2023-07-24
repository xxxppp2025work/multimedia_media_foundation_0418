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

#ifndef HISTREAMER_PLUGIN_PLUGINS_CODEC_UTILS_H
#define HISTREAMER_PLUGIN_PLUGINS_CODEC_UTILS_H

#include <iostream>
#include "codec_buffer_pool.h"
#include "display_type.h"
#include "OMX_Video.h"

#include "v1_0/codec_types.h"
#include "v1_0/codec_component_proxy.h"
#include "v1_0/icodec_component_manager.h"
using namespace OHOS::HDI::Codec::V1_0;

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {

class CodecComponentHdi: public CodecComponentProxy {
public:
    CodecComponentHdi();
    //static CodecComponentProxy& GetInstance();
    ~CodecComponentHdi() ;
    void DecStrongRef(const void *objectId){
        //ComponentDeInit_();
    }
};

std::string HdfStatus2String(int32_t status);

std::string OmxErrorType2String(uint32_t errorType);

Status TransHdiRetVal2Status(const int32_t& ret);

uint32_t Translate2omxFlagSet(uint64_t pluginFlags);

uint64_t Translate2PluginFlagSet(uint32_t omxBufFlag);
std::string OmxStateToString(OMX_STATETYPE state);

OMX_VIDEO_CODINGTYPE CodingTypeHstToHdi(const std::string& format);
OMX_COLOR_FORMATTYPE FormatHstToOmx(const VideoPixelFormat format);

uint32_t GetOmxBufferType(const MemoryType& bufMemType, bool isInput);
template <typename T>
inline void InitHdiParam(T& param, struct CompVerInfo& verInfo)
{
    memset_s(&param, sizeof(param), 0x0, sizeof(param));
    param.size = sizeof(param);
    param.version = verInfo.compVersion;
}

template <typename T>
inline void InitOmxParam(T& param, struct CompVerInfo& verInfo)
{
    memset_s(&param, sizeof(param), 0x0, sizeof(param));
    param.nSize = sizeof(param);
    param.nVersion = verInfo.compVersion;
}

template <typename U>
inline int32_t HdiSetParameter(uint32_t paramIndex, U& param)
{
    return component->SetParameter(paramIndex, reinterpret_cast<int8_t*>(&param), sizeof(param));
}

template <typename U>
inline int32_t HdiGetParameter(uint32_t paramIndex, U& param)
{
    return component->GetParameter(paramIndex, reinterpret_cast<int8_t*>(&param), sizeof(param));
}

template <typename U>
inline int32_t HdiSendCommand(OMX_COMMANDTYPE cmd, uint32_t param, U&& cmdData)
{
    return component->SendCommand(cmd, param, reinterpret_cast<int8_t*>(&cmdData), sizeof(cmdData));
}

template <typename U>
inline int32_t HdiFillThisBuffer(U* buffer)
{
    return component->FillThisBuffer(buffer);
}

template <typename U>
inline int32_t HdiEmptyThisBuffer(U* buffer)
{
    return component->EmptyThisBuffer(buffer);
}

template <typename T>
inline void ObjectToVector(T& param, std::vector<int8_t>& vec)
{
    vec.clear();
    int8_t *paramPointer = (int8_t *)&param;
    vec.insert(vec.end(), paramPointer, paramPointer + sizeof(param));
}

template <typename T>
inline void VectorToObject(std::vector<int8_t> &vec, T &param)
{
    (void)::memcpy_s(&param, sizeof(param), vec.data(), vec.size());
    vec.clear();
}

} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_PLUGINS_CODEC_UTILS_H
#endif