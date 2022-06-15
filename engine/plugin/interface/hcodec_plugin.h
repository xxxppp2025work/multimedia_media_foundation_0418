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

#ifndef HISTREAMER_PLUGIN_INTF_HCODEC_PLUGIN_H
#define HISTREAMER_PLUGIN_INTF_HCODEC_PLUGIN_H

#ifdef __cplusplus
extern "C" {
#endif
#include "codec_component_if.h"
#include "codec_component_manager.h"
#include "codec_component_type.h"
#ifdef __cplusplus
};
#endif

#include "plugin_definition.h"

namespace OHOS {
namespace Media {
namespace Plugin {
#define CODEC_PACKAGE_DEFINITION(packageName)                                                             \
static int32_t CodecGetComponentNum();                                                                    \
static int32_t CodecGetComponentCapabilityList(CodecCompCapability *capList, int32_t count);              \
static int32_t CodecCreateComponent(struct CodecComponentType **component, uint32_t *componentId, char *compName, \
                                    int64_t appData, struct CodecCallbackType *callbacks);            \
static int32_t CodecDestoryComponent(uint32_t componentId);                                               \
static CodecComponentManager PLUGIN_PASTE(CompManager_, packageName)  = {                     \
.GetComponentNum = CodecGetComponentNum,                                                     \
.GetComponentCapabilityList = CodecGetComponentCapabilityList,                               \
.CreateComponent = CodecCreateComponent,                                                     \
.DestoryComponent = CodecDestoryComponent,                                                   \
};                                                                                           \
PLUGIN_EXPORT CodecComponentManager* PLUGIN_PASTE(GetCompManager_, packageName)()            \
{                                                                                            \
    return &(PLUGIN_PASTE(CompManager_, packageName));                                         \
}

/*#define CODEC_PACKAGE_DEFINITION(packageName)                                                             \
static int32_t GetComponentNum(); \
static int32_t GetComponentCapabilityList(CodecCompCapability *capList, int32_t count); \
static int32_t CreateComponent(struct CodecComponentType **component, uint32_t *componentId, char *compName, \
                               int64_t appData, struct CodecCallbackType *callbacks); \
static int32_t DestoryComponent(uint32_t componentId);*/


/*extern int32_t GetComponentNum();
extern int32_t GetComponentCapabilityList(CodecCompCapability *capList, int32_t count);
extern int32_t CreateComponent(struct CodecComponentType **component, uint32_t *componentId, char *compName,
                               int64_t appData, struct CodecCallbackType *callbacks);
extern int32_t DestoryComponent(uint32_t componentId);*/


#define CODEC_COMPONENT_DEFINITION(codecName) \
static int32_t CodecGetComponentVersion(struct CodecComponentType *self, struct CompVerInfo *verInfo); \
static int32_t CodecSendCommand(struct CodecComponentType *self, enum OMX_COMMANDTYPE cmd, uint32_t param, \
                                int8_t *cmdData, uint32_t cmdDataLen); \
static int32_t CodecGetParameter(struct CodecComponentType *self, uint32_t paramIndex, int8_t *paramStruct,\
                                 uint32_t paramStructLen); \
static int32_t CodecSetParameter(struct CodecComponentType *self, uint32_t index, int8_t *paramStruct, \
                                 uint32_t paramStructLen); \
static int32_t CodecGetConfig(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct,      \
                              uint32_t cfgStructLen); \
static int32_t CodecSetConfig(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct,      \
                              uint32_t cfgStructLen); \
static int32_t CodecGetExtensionIndex(struct CodecComponentType *self, const char *paramName, uint32_t *indexType); \
static int32_t CodecGetState(struct CodecComponentType *self, enum OMX_STATETYPE *state); \
static int32_t CodecComponentTunnelRequest(struct CodecComponentType *self, uint32_t port, int32_t tunneledComp,    \
                                           uint32_t tunneledPort, struct OMX_TUNNELSETUPTYPE *tunnelSetup); \
static int32_t CodecUseBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer); \
static int32_t CodecAllocateBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer); \
static int32_t CodecFreeBuffer(struct CodecComponentType *self, uint32_t portIndex, const struct OmxCodecBuffer *buffer); \
static int32_t CodecEmptyThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer); \
static int32_t CodecFillThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer); \
static int32_t CodecSetCallbacks(struct CodecComponentType *self, struct CodecCallbackType *callback, int64_t appData); \
static int32_t CodecComponentDeInit(struct CodecComponentType *self); \
static int32_t CodecUseEglImage(struct CodecComponentType *self, struct OmxCodecBuffer *buffer, uint32_t portIndex, \
                                int8_t *eglImage, uint32_t eglImageLen); \
static int32_t CodecComponentRoleEnum(struct CodecComponentType *self, uint8_t *role, uint32_t roleLen, uint32_t index); \
static CodecComponentType PLUGIN_PASTE(ComponentType_, codecName) = {                                 \
    .GetComponentVersion = CodecGetComponentVersion,  \
    .SendCommand = CodecSendCommand, \
    .GetParameter = CodecGetParameter, \
    .SetParameter = CodecSetParameter, \
    .GetConfig = CodecGetConfig, \
    .SetConfig = CodecSetConfig, \
    .GetExtensionIndex = CodecGetExtensionIndex, \
    .GetState = CodecGetState, \
    .ComponentTunnelRequest = CodecComponentTunnelRequest, \
    .UseBuffer = CodecUseBuffer, \
    .AllocateBuffer = CodecAllocateBuffer, \
    .FreeBuffer = CodecFreeBuffer, \
    .EmptyThisBuffer = CodecEmptyThisBuffer, \
    .FillThisBuffer = CodecFillThisBuffer, \
    .SetCallbacks = CodecSetCallbacks, \
    .ComponentDeInit = CodecComponentDeInit, \
    .UseEglImage = CodecUseEglImage, \
    .ComponentRoleEnum = CodecComponentRoleEnum, \
}; \
PLUGIN_EXPORT CodecComponentType* PLUGIN_PASTE(GetCompType_, codecName)()      \
{                                                                                            \
    return &(PLUGIN_PASTE(ComponentType_, codecName));                                         \
}
} // Plugin
} // Media
} // OHOS
#endif // HISTREAMER_PLUGIN_INTF_HCODEC_PLUGIN_H
