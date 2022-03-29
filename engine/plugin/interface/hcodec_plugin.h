/*
 * Copyright (c) 2021-2021 Huawei Device Co., Ltd.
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

#include "codec_type.h"
#include "plugin_definition.h"

namespace OHOS {
namespace Media {
namespace Plugin {
typedef struct {
    int32_t (*Init)();
    int32_t (*Deinit)();
    int32_t (*EnumerateCapability)(uint32_t index, CodecCapbility* cap);
    int32_t (*GetCapability)(AvCodecMime mime, CodecType type, uint32_t flags, CodecCapbility* cap);
    int32_t (*Create)(const char* name, CODEC_HANDLETYPE* handle);
    int32_t (*CreateByType)(CodecType type, AvCodecMime mime, const Param *attr, int attrNum, CODEC_HANDLETYPE* handle);
    int32_t (*Destroy)(CODEC_HANDLETYPE handle);
    int32_t (*SetPortMode)(CODEC_HANDLETYPE handle, AllocateBufferMode mode, BufferType type);
    int32_t (*SetParameter)(CODEC_HANDLETYPE handle, const Param* params, int paramCnt);
    int32_t (*GetParameter)(CODEC_HANDLETYPE handle, Param* params, int paramCnt);
    int32_t (*Start)(CODEC_HANDLETYPE handle);
    int32_t (*Stop)(CODEC_HANDLETYPE handle);
    int32_t (*Reset)(CODEC_HANDLETYPE handle);
    int32_t (*Flush)(CODEC_HANDLETYPE handle);
    int32_t (*QueueInput)(CODEC_HANDLETYPE handle, const CodecIoInfo* inputData, uint32_t timeoutMs);
    int32_t (*DequeInput)(CODEC_HANDLETYPE handle, uint32_t timeoutMs, CodecIoInfo* inputData);
    int32_t (*QueueOutput)(CODEC_HANDLETYPE handle, CodecIoInfo* outInfo, uint32_t timeoutMs, int releaseFenceFd);
    int32_t (*DequeueOutput)(CODEC_HANDLETYPE handle, uint32_t timeoutMs, int* acquireFd, CodecIoInfo* outInfo);
    int32_t (*SetCallback)(CODEC_HANDLETYPE handle, const CodecCallback* cb, UINTPTR instance);
    int32_t codecRank;
    LicenseType codecLicense;
    uint32_t codecInfVersion;
} HCodec;

#define CODEC_STORE_DEFINITION(storeName, license, rank) \
static int32_t CodecInit(); \
static int32_t CodecDeinit(); \
static int32_t CodecEnumerateCapability(uint32_t index, CodecCapbility* cap); \
static int32_t CodecGetCapability(AvCodecMime mime, CodecType type, uint32_t flags, CodecCapbility* cap); \
static int32_t CodecCreate(const char* name, CODEC_HANDLETYPE* handle); \
static int32_t CodecCreateByType(CodecType type, AvCodecMime mime, const Param *attr, int attrNum, CODEC_HANDLETYPE* handle); \
static int32_t CodecDestroy(CODEC_HANDLETYPE handle); \
static int32_t CodecSetPortMode(CODEC_HANDLETYPE handle, AllocateBufferMode mode, BufferType type); \
static int32_t CodecSetParameter(CODEC_HANDLETYPE handle, const Param* params, int paramCnt); \
static int32_t CodecGetParameter(CODEC_HANDLETYPE handle, Param* params, int paramCnt); \
static int32_t CodecStart(CODEC_HANDLETYPE handle); \
static int32_t CodecStop(CODEC_HANDLETYPE handle); \
static int32_t CodecReset(CODEC_HANDLETYPE handle); \
static int32_t CodecFlush(CODEC_HANDLETYPE handle); \
static int32_t CodecQueueInput(CODEC_HANDLETYPE handle, const CodecIoInfo* inputData, uint32_t timeoutMs); \
static int32_t CodecDequeInput(CODEC_HANDLETYPE handle, uint32_t timeoutMs, CodecIoInfo* inputData); \
static int32_t CodecQueueOutput(CODEC_HANDLETYPE handle, CodecIoInfo* outInfo, uint32_t timeoutMs, int releaseFenceFd); \
static int32_t CodecDequeueOutput(CODEC_HANDLETYPE handle, uint32_t timeoutMs, int* acquireFd, CodecIoInfo* outInfo); \
static int32_t CodecSetCallback(CODEC_HANDLETYPE handle, const CodecCallback* cb, UINTPTR instance); \
static OHOS::Media::Plugin::HCodec PLUGIN_PASTE(HCodec_, storeName) = { \
    .Init = CodecInit, \
    .Deinit = CodecDeinit, \
    .EnumerateCapability = CodecEnumerateCapability, \
    .GetCapability = CodecGetCapability, \
    .Create = CodecCreate, \
    .CreateByType = CodecCreateByType, \
    .Destroy = CodecDestroy, \
    .SetPortMode = CodecSetPortMode, \
    .SetParameter = CodecSetParameter, \
    .GetParameter = CodecGetParameter, \
    .Start = CodecStart, \
    .Stop = CodecStop, \
    .Reset = CodecReset, \
    .Flush = CodecFlush, \
    .QueueInput = CodecQueueInput, \
    .DequeInput = CodecDequeInput, \
    .QueueOutput = CodecQueueOutput, \
    .DequeueOutput = CodecDequeueOutput, \
    .SetCallback = CodecSetCallback, \
    .codecRank = (rank), \
    .codecLicense = (license), \
    .codecInfVersion = PLUGIN_INTERFACE_VERSION, \
}; \
PLUGIN_EXPORT OHOS::Media::Plugin::HCodec* PLUGIN_PASTE(GetHCodec_, storeName)() \
{ \
    return &(PLUGIN_PASTE(HCodec_, storeName)); \
}
} // Plugin
} // Media
} // OHOS
#endif // HISTREAMER_PLUGIN_INTF_HCODEC_PLUGIN_H
