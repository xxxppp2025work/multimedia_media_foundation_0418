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

#ifdef VIDEO_SUPPORT

#define HST_LOG_TAG "VideoAsyncDecoderFilter"

#include "video_async_decoder_filter.h"
#include "factory/filter_factory.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "osal/utils/util.h"
#include "plugin/common/surface_allocator.h"
#include "utils/steady_clock.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
const uint32_t DEFAULT_IN_BUFFER_POOL_SIZE = 200;
const uint32_t DEFAULT_OUT_BUFFER_POOL_SIZE = 8;
const float VIDEO_PIX_DEPTH = 1.5;
static uint32_t VIDEO_ALIGN_SIZE = 16;
static uint32_t DEFAULT_TRY_DECODE_TIME = 10;
const int32_t MAX_OUT_DECODED_DATA_SIZE_PER_FRAME = 20 * 1024; // 20kB

static AutoRegisterFilter<VideoAsyncDecoderFilter> g_registerFilterHelper("builtin.player.videodecoder");

VideoAsyncDecoderFilter::VideoAsyncDecoderFilter(const std::string& name) : AsyncCodecFilter(name)
{
    MEDIA_LOG_I("video decoder ctor called");
    filterType_ = FilterType::VIDEO_DECODER;
    bufferMetaType_ = Plugin::BufferMetaType::VIDEO;
}

VideoAsyncDecoderFilter::~VideoAsyncDecoderFilter()
{
    MEDIA_LOG_D("video decoder dtor called");
}

uint32_t VideoAsyncDecoderFilter::GetInBufferPoolSize()
{
    return DEFAULT_IN_BUFFER_POOL_SIZE;
}

uint32_t VideoAsyncDecoderFilter::GetOutBufferPoolSize()
{
    return DEFAULT_OUT_BUFFER_POOL_SIZE;
}

uint32_t VideoAsyncDecoderFilter::CalculateBufferSize(const std::shared_ptr<const OHOS::Media::Plugin::Meta>& meta)
{
    uint32_t bufferSize = 0;
    uint32_t vdecWidth;
    uint32_t vdecHeight;
    Plugin::VideoPixelFormat vdecFormat;

    if (!meta->GetUint32(Plugin::MetaID::VIDEO_WIDTH, vdecWidth)) {
        MEDIA_LOG_E("Get video width fail");
        return 0;
    }
    if (!meta->GetUint32(Plugin::MetaID::VIDEO_HEIGHT, vdecHeight)) {
        MEDIA_LOG_E("Get video width height");
        return 0;
    }
    if (!meta->GetData<Plugin::VideoPixelFormat>(Plugin::MetaID::VIDEO_PIXEL_FORMAT, vdecFormat)) {
        MEDIA_LOG_E("Get video pixel format fail");
        return 0;
    }

    // YUV420: size = stride * height * 1.5
    uint32_t stride = Plugin::AlignUp(vdecWidth, VIDEO_ALIGN_SIZE);
    if (vdecFormat == Plugin::VideoPixelFormat::YUV420P ||
        vdecFormat == Plugin::VideoPixelFormat::NV21 ||
        vdecFormat == Plugin::VideoPixelFormat::NV12) {
        bufferSize = static_cast<uint32_t>(Plugin::AlignUp(stride, VIDEO_ALIGN_SIZE) *
                                           Plugin::AlignUp(vdecHeight, VIDEO_ALIGN_SIZE) * VIDEO_PIX_DEPTH);
        MEDIA_LOG_D("Output buffer size: " PUBLIC_LOG_U32, bufferSize);
    } else {
        // need to check video sink support and calc buffer size
        MEDIA_LOG_E("Unsupported video pixel format: " PUBLIC_LOG_U32, vdecFormat);
    }
    return bufferSize;
}

Plugin::TagMap VideoAsyncDecoderFilter::GetNegotiateParams(const Plugin::TagMap& upstreamParams)
{
    // video, need to get the max buffer num from plugin capability when use hdi as codec plugin interfaces
    Plugin::TagMap proposeParams = upstreamParams;
    proposeParams.insert({Plugin::Tag::VIDEO_MAX_SURFACE_NUM,
                          static_cast<uint32_t>(GetOutBufferPoolSize())});
    return proposeParams;
}

std::shared_ptr<Allocator> VideoAsyncDecoderFilter::GetAllocator()
{
#if !defined(OHOS_LITE)
    // Use sink allocator first, zero copy while passing data
    Plugin::Tag tag = Plugin::Tag::BUFFER_ALLOCATOR;
    auto ite = sinkParams_.find(tag);
    if (ite != std::end(sinkParams_)) {
        if (ite->second.SameTypeWith(typeid(std::shared_ptr<Plugin::SurfaceAllocator>))) {
            return Plugin::AnyCast<std::shared_ptr<Plugin::SurfaceAllocator>>(ite->second);
        }
    }
#endif
    return plugin_->GetAllocator();
}

void VideoAsyncDecoderFilter::SetMaxSamplesPerFrame(std::shared_ptr<Plugin::Meta>& meta)
{
    MEDIA_LOG_D("video not need implement this func.");
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif