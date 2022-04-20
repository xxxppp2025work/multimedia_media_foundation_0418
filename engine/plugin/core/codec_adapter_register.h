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

#ifndef HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_REGISTER_H
#define HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_REGISTER_H

#include "plugin/interface/hcodec_plugin.h"

namespace OHOS {
namespace Media {
namespace Plugin {
extern void RegisterOneCodecStore(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                                  const std::string& storeName, const HCodec* hCodec);
extern void UnRegisterOneCodecStore(const std::string& storeName);

#define CODEC_STORE_DECLARE(storeName) \
extern "C" OHOS::Media::Plugin::HCodec* PLUGIN_PASTE(GetHCodec_, storeName)()

#define REGISTER_CODEC_STORE(storeName, reg) \
RegisterOneCodecStore(reg, #storeName, PLUGIN_PASTE(GetHCodec_, storeName)())

#define UNREGISTER_CODEC_STORE(storeName) \
UnRegisterOneCodecStore(#storeName)

CODEC_STORE_DECLARE(HdiTest_Ffmpeg);

void RegisterStaticCodecStores(std::shared_ptr<OHOS::Media::Plugin::Register> reg)
{
    REGISTER_CODEC_STORE(HdiTest_Ffmpeg, reg);
}

void UnRegisterStaticCodecStore()
{
    UNREGISTER_CODEC_STORE(HdiTest_Ffmpeg);
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_REGISTER_H
