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

#ifndef HISTREAMER_PLUGIN_CORE_HDI_CALLBACK_H
#define HISTREAMER_PLUGIN_CORE_HDI_CALLBACK_H

#include "hdi_adapter.h"
//#include "v1_0/codec_types.h"
//#include "v1_0/icodec_callback.h"

namespace OHOS {
namespace Media {
namespace Plugin {
//class CodecHdiCallback : public OHOS::HDI::Codec::V1_0::ICodecCallback {
//public:
//    CodecHdiCallback(std::shared_ptr<HdiAdapter> hdiCodec);
//    virtual ~CodecHdiCallback() = default;
//
//    int32_t EventHandler(uint32_t omxEventType, const OHOS::HDI::Codec::V1_0::EventInfo &info) override;
//
//    int32_t EmptyBufferDone(int64_t appData, const OHOS::HDI::Codec::V1_0::OmxCodecBuffer &buffer) override;
//
//    int32_t FillBufferDone(int64_t appData, const OHOS::HDI::Codec::V1_0::OmxCodecBuffer &buffer) override;
//
//private:
//    std::shared_ptr<HdiAdapter> hdiAdapter_;
//};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_HDI_CALLBACK_H
#endif