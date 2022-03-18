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

#define HST_LOG_TAG "AudioAsyncDecoderFilter"

#include "audio_async_decoder_filter.h"
#include "osal/utils/util.h"
#include "common/plugin_utils.h"
#include "factory/filter_factory.h"
#include "filters/common/dump_buffer.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "osal/utils/util.h"
#include "utils/steady_clock.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
static AutoRegisterFilter<AudioAsyncDecoderFilter> g_registerFilterHelper("builtin.player.audiodecoder");

AudioAsyncDecoderFilter::AudioAsyncDecoderFilter(const std::string &name): AsyncCodecFilter(name)
{
    filterType_ = FilterType::AUDIO_DECODER;
    bufferMetaType_ = Plugin::BufferMetaType::AUDIO;
    MEDIA_LOG_D("audio async codec ctor called");
    MEDIA_LOG_I("ThreadMode: ASYNC");
}

AudioAsyncDecoderFilter::~AudioAsyncDecoderFilter()
{
    MEDIA_LOG_D("audio async codec dtor called");
}
} // Pipeline
} // Media
} // OHOS