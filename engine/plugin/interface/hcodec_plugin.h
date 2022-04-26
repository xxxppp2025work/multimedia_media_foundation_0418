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

#include "codec_component_if.h"
#include "codec_component_manager.h"
#include "codec_component_type.h"
#include "plugin_definition.h"

namespace OHOS {
namespace Media {
namespace Plugin {
typedef struct {
    int32_t (*GetComponentNum)();
    int32_t (*GetComponentCapabilityList)(CodecCompCapability *capList, int32_t count);
    int32_t (*CreateComponent)(struct CodecComponentType **component, char *compName, void *appData,
                               int32_t appDataSize, struct CodecCallbackType *callbacks);
    int32_t (*DestoryComponent)(struct CodecComponentType *component);
    int32_t (*GetComponentVersion)(struct CodecComponentType *self, struct CompVerInfo *verInfo);
    int32_t (*SendCommand)(struct CodecComponentType *self, enum OMX_COMMANDTYPE cmd, uint32_t param,
                           int8_t *cmdData, uint32_t cmdDataLen);
    int32_t (*GetParameter)(struct CodecComponentType *self, uint32_t paramIndex, int8_t *paramStruct,
                            uint32_t paramStructLen);
    int32_t (*SetParameter)(struct CodecComponentType *self, uint32_t index, int8_t *paramStruct,
                            uint32_t paramStructLen);
    int32_t (*GetConfig)(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct, uint32_t cfgStructLen);
    int32_t (*SetConfig)(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct, uint32_t cfgStructLen);
    int32_t (*GetExtensionIndex)(struct CodecComponentType *self, const char *paramName, uint32_t *indexType);
    int32_t (*GetState)(struct CodecComponentType *self, enum OMX_STATETYPE *state);
    int32_t (*ComponentTunnelRequest)(struct CodecComponentType *self, uint32_t port, int32_t tunneledComp,
                                      uint32_t tunneledPort, struct OMX_TUNNELSETUPTYPE *tunnelSetup);
    int32_t (*UseBuffer)(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer);
    int32_t (*AllocateBuffer)(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer);
    int32_t (*FreeBuffer)(struct CodecComponentType *self, uint32_t portIndex, const struct OmxCodecBuffer *buffer);
    int32_t (*EmptyThisBuffer)(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer);
    int32_t (*FillThisBuffer)(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer);
    int32_t (*SetCallbacks)(struct CodecComponentType *self, struct CodecCallbackType *callback,
                            int8_t *appData, uint32_t appDataLen);
    int32_t (*ComponentDeInit)(struct CodecComponentType *self);
    int32_t (*UseEglImage)(struct CodecComponentType *self, struct OmxCodecBuffer *buffer, uint32_t portIndex,
                           int8_t *eglImage, uint32_t eglImageLen);
    int32_t (*ComponentRoleEnum)(struct CodecComponentType *self, uint8_t *role, uint32_t roleLen, uint32_t index);
    int32_t (*EventHandler)(struct CodecCallbackType *self, enum OMX_EVENTTYPE event, struct EventInfo *info);
    int32_t (*EmptyBufferDone)(struct CodecCallbackType *self, int8_t *appData,
                               uint32_t appDataLen, const struct OmxCodecBuffer *buffer);
    int32_t (*FillBufferDone)(struct CodecCallbackType *self, int8_t* appData,
                              uint32_t appDataLen, struct OmxCodecBuffer* buffer);
    int32_t codecRank;
    LicenseType codecLicense;
    uint32_t codecInfVersion;
} HCodec;

#define CODEC_PACKAGE_DEFINITION(packageName, license, rank) \
static int32_t CodecGetComponentNum(); \
static int32_t CodecGetComponentCapabilityList(CodecCompCapability *capList, int32_t count); \
static int32_t CodecCreateComponent(struct CodecComponentType **component, char *compName, void *appData, \
                                    int32_t appDataSize, struct CodecCallbackType *callbacks); \
static int32_t CodecDestoryComponent(struct CodecComponentType *component); \
static int32_t CodecGetComponentVersion(struct CodecComponentType *self, struct CompVerInfo *verInfo); \
static int32_t CodecSendCommand(struct CodecComponentType *self, enum OMX_COMMANDTYPE cmd, uint32_t param, \
                                int8_t *cmdData, uint32_t cmdDataLen); \
static int32_t CodecGetParameter(struct CodecComponentType *self, uint32_t paramIndex, int8_t *paramStruct, \
                                 uint32_t paramStructLen); \
static int32_t CodecSetParameter(struct CodecComponentType *self, uint32_t index, int8_t *paramStruct, \
                                 uint32_t paramStructLen); \
static int32_t CodecGetConfig(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct,         \
                              uint32_t cfgStructLen); \
static int32_t CodecSetConfig(struct CodecComponentType *self, uint32_t index, int8_t *cfgStruct,         \
                              uint32_t cfgStructLen); \
static int32_t CodecGetExtensionIndex(struct CodecComponentType *self, const char *paramName, uint32_t *indexType); \
static int32_t CodecGetState(struct CodecComponentType *self, enum OMX_STATETYPE *state); \
static int32_t CodecComponentTunnelRequest(struct CodecComponentType *self, uint32_t port, int32_t tunneledComp, \
                                           uint32_t tunneledPort, struct OMX_TUNNELSETUPTYPE *tunnelSetup); \
static int32_t CodecUseBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer); \
static int32_t CodecAllocateBuffer(struct CodecComponentType *self, uint32_t portIndex, struct OmxCodecBuffer *buffer); \
static int32_t CodecFreeBuffer(struct CodecComponentType *self, uint32_t portIndex, const struct OmxCodecBuffer *buffer); \
static int32_t CodecEmptyThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer); \
static int32_t CodecFillThisBuffer(struct CodecComponentType *self, const struct OmxCodecBuffer *buffer); \
static int32_t CodecSetCallbacks(struct CodecComponentType *self, struct CodecCallbackType *callback,    \
                                 int8_t *appData, uint32_t appDataLen); \
static int32_t CodecComponentDeInit(struct CodecComponentType *self); \
static int32_t CodecUseEglImage(struct CodecComponentType *self, struct OmxCodecBuffer *buffer, uint32_t portIndex, \
                                int8_t *eglImage, uint32_t eglImageLen); \
static int32_t CodecComponentRoleEnum(struct CodecComponentType *self, uint8_t *role, uint32_t roleLen, uint32_t index); \
static int32_t CodecEventHandler(struct CodecCallbackType *self, enum OMX_EVENTTYPE event, struct EventInfo *info); \
static int32_t CodecEmptyBufferDone(struct CodecCallbackType *self, int8_t *appData, uint32_t appDataLen, \
                                    const struct OmxCodecBuffer *buffer);      \
static int32_t CodecFillBufferDone(struct CodecCallbackType *self, int8_t* appData,uint32_t appDataLen, \
                                   struct OmxCodecBuffer* buffer);    \
static OHOS::Media::Plugin::HCodec PLUGIN_PASTE(HCodec_, packageName) = { \
    .GetComponentNum = CodecGetComponentNum, \
    .GetComponentCapabilityList = CodecGetComponentCapabilityList, \
    .CreateComponent = CodecCreateComponent, \
    .DestoryComponent = CodecDestoryComponent, \
    .GetComponentVersion = CodecGetComponentVersion, \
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
    .EventHandler = CodecEventHandler, \
    .EmptyBufferDone = CodecEmptyBufferDone, \
    .FillBufferDone = CodecFillBufferDone, \
    .codecRank = (rank), \
    .codecLicense = (license), \
    .codecInfVersion = PLUGIN_INTERFACE_VERSION, \
}; \
PLUGIN_EXPORT OHOS::Media::Plugin::HCodec* PLUGIN_PASTE(GetHCodec_, packageName)() \
{ \
    return &(PLUGIN_PASTE(HCodec_, packageName)); \
}
} // Plugin
} // Media
} // OHOS
#endif // HISTREAMER_PLUGIN_INTF_HCODEC_PLUGIN_H
