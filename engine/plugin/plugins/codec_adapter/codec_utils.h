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
#include "hdf_base.h"
#include "OMX_Component.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
using namespace OHOS::HDI::Codec::V1_0;
std::string HdfStatus2String(int32_t status);

std::string OmxErrorType2String(uint32_t errorType);

Status TransHdiRetVal2Status(const int32_t& ret);

uint32_t Translate2omxFlagSet(uint64_t pluginFlags);

uint64_t Translate2PluginFlagSet(uint32_t omxBufFlag);
std::string CodecStateToString(CodecStateType state);

OMX_VIDEO_CODINGTYPE CodingTypeHstToHdi(const std::string& format);
OMX_COLOR_FORMATTYPE FormatHstToOmx(const VideoPixelFormat format);

uint32_t GetOmxBufferType(const MemoryType& bufMemType, bool isInput);
template <typename T>
void ObjectToVector(T& param, std::vector<int8_t>& vec)
{
    vec.clear();
    auto paramPointer = reinterpret_cast<int8_t*>(&param);
    vec.insert(vec.end(), paramPointer, paramPointer + sizeof(param));
}

template <typename T>
int32_t VectorToObject(std::vector<int8_t>& vec, T& param)
{
    auto ret = memcpy_s(&param, sizeof(param), vec.data(), vec.size());
    if (ret != EOK) {
        return HDF_FAILURE;
    }
    vec.clear();
    return HDF_SUCCESS;
}

template <typename T>
inline void InitHdiParam(T& param, CompVerInfo& verInfo)
{
    memset_s(&param, sizeof(param), 0x0, sizeof(param));
    param.size = sizeof(param);
    param.version.nVersion = verInfo.compVersion.nVersion;
}

template <typename T>
inline void InitOmxParam(T& param, CompVerInfo& verInfo)
{
    memset_s(&param, sizeof(param), 0x0, sizeof(param));
    param.nSize = sizeof(param);
    param.nVersion.nVersion = verInfo.compVersion.nVersion;
}

template <typename T, typename U>
inline int32_t HdiSetParameter(T& component, uint32_t paramIndex, U& param)
{
    std::vector<int8_t> inVec;
    inVec.insert(inVec.end(), reinterpret_cast<int8_t *>(&param),
                 reinterpret_cast<int8_t *>(&param) + sizeof(param));
    return component->SetParameter(paramIndex, inVec);
}

template <typename T, typename U>
inline int32_t HdiGetParameter(T& component, uint32_t paramIndex, U& param)
{
    std::vector<int8_t> inVec;
    std::vector<int8_t> outVec;
    inVec.insert(inVec.end(), reinterpret_cast<int8_t*>(&param),
                 reinterpret_cast<int8_t*>(&param) + sizeof(param));
    int32_t ret = component->GetParameter(paramIndex, inVec, outVec);
    auto rc = memcpy_s(&param, sizeof(param), outVec.data(), outVec.size());
    return rc == EOK ? ret : HDF_FAILURE;
}

template <typename T, typename U>
inline int32_t HdiSendCommand(T& component, CodecCommandType cmd, uint32_t param, U&& cmdData)
{
    std::vector<int8_t> inVec;
    inVec.insert(inVec.end(), reinterpret_cast<int8_t*>(&cmdData),
                 reinterpret_cast<int8_t*>(&cmdData) + sizeof(cmdData));
    return component->SendCommand(cmd, param, inVec);
}

template <typename T, typename U>
inline int32_t HdiFillThisBuffer(T& component, U& buffer)
{
    return component->FillThisBuffer(buffer);
}

template <typename T, typename U>
inline int32_t HdiEmptyThisBuffer(T& component, U& buffer)
{
    return component->EmptyThisBuffer(buffer);
}
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_PLUGINS_CODEC_UTILS_H
#endif