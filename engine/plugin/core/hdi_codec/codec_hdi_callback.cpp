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

#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)

#ifndef HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#define HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H

#include "codec_hdi_callback.h"
//#include "foundation/log.h"
//#include "hdi_adapter.h"

namespace OHOS {
namespace Media {
namespace Plugin {
//CodecHdiCallback::CodecHdiCallback(std::shared_ptr<HdiAdapter> hdiAdapter)
//{
//    hdiAdapter_ = hdiAdapter;
//}
//
//int32_t CodecHdiCallback::EventHandler(uint32_t omxEventType, const OHOS::HDI::Codec::V1_0::EventInfo& info)
//{
//    FALSE_LOG_MSG(hdiAdapter_ != nullptr, "hdiAdapter is nullptr");
//    return hdiAdapter_->EventHandler(omxEventType, info);
//}
//
//int32_t CodecHdiCallback::EmptyBufferDone(int64_t appData, const OHOS::HDI::Codec::V1_0::OmxCodecBuffer &buffer)
//{
//    (void)appData;
//    FALSE_LOG_MSG(hdiAdapter_ != nullptr, "hdiAdapter is nullptr");
//    return hdiAdapter_->EmptyBufferDone(buffer);
//}
//
//int32_t CodecHdiCallback::FillBufferDone(int64_t appData, const OHOS::HDI::Codec::V1_0::OmxCodecBuffer &buffer)
//{
//    (void)appData;
//    FALSE_LOG_MSG(hdiAdapter_ != nullptr, "hdiAdapter is nullptr");
//    return hdiAdapter_->FillBufferDone(buffer);
//}
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#endif
