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
#include "utils/steady_clock.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
const uint32_t DEFAULT_IN_BUFFER_POOL_SIZE = 200;
const uint32_t DEFAULT_OUT_BUFFER_POOL_SIZE = 8;
const float VIDEO_PIX_DEPTH = 1.5;
static uint32_t VIDEO_ALIGN_SIZE = 16;
static uint32_t DEFAULT_TRY_DECODE_TIME = 10;

static AutoRegisterFilter<VideoAsyncDecoderFilter> g_registerFilterHelper("builtin.player.videodecoder");

VideoAsyncDecoderFilter::VideoAsyncDecoderFilter(const std::string& name) : AsyncCodecFilter(name)
{
    MEDIA_LOG_I("video decoder ctor called");
    vdecFormat_.width = 0;
    vdecFormat_.height = 0;
}

VideoAsyncDecoderFilter::~VideoAsyncDecoderFilter()
{
    MEDIA_LOG_D("video decoder dtor called");
}

ErrorCode VideoAsyncDecoderFilter::Prepare()
{
    MEDIA_LOG_D("video async decoder prepare called");
    if (!outBufQue_) {
        outBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("vdecFilterOutBufQue", DEFAULT_OUT_BUFFER_POOL_SIZE);
    } else {
        outBufQue_->SetActive(true);
    }
    if (!inBufQue_) {
        inBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("vdecFilterInBufQue", DEFAULT_IN_BUFFER_POOL_SIZE);
    } else {
        inBufQue_->SetActive(true);
    }
    auto err = AsyncCodecFilter::Prepare();
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(err, "Video async prepare error because of async codec prepare error");
    return ErrorCode::SUCCESS;
}

bool VideoAsyncDecoderFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta)
{
    PROFILE_BEGIN("async codec configure begin");
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    FALSE_RET_V_MSG_E(plugin_ != nullptr && pluginInfo_ != nullptr, false,
                      "can't configure decoder when no plugin available");
    if (upstreamMeta->GetString(Plugin::MetaID::MIME, vdecFormat_.mime)) {
        MEDIA_LOG_I("mime: " PUBLIC_LOG "s", vdecFormat_.mime.c_str());
    }
    auto thisMeta = std::make_shared<Plugin::Meta>();
    FALSE_RET_V_MSG_E(MergeMetaWithCapability(*upstreamMeta, capNegWithDownstream_, *thisMeta), false,
                      "can't configure decoder plugin since meta is not compatible with negotiated caps");
    auto targetOutPort = GetRouteOutPort(inPort);
    FALSE_RET_V_MSG_E(targetOutPort != nullptr, false, "encoder out port is not found");
    FALSE_RET_V_MSG_E(targetOutPort->Configure(thisMeta), false, "fail to configure downstream");
    auto err = ConfigureToStartPluginLocked(thisMeta);
    if (err != ErrorCode::SUCCESS) {
        MEDIA_LOG_E("decoder configure error");
        OnEvent({name_, EventType::EVENT_ERROR, err});
        return false;
    }
    if (handleFrameTask_) {
        handleFrameTask_->Start();
    }
    if (pushTask_) {
        pushTask_->Start();
    }
    state_ = FilterState::READY;
    OnEvent({name_, EventType::EVENT_READY, err});
    MEDIA_LOG_I("decoder send EVENT_READY");
    PROFILE_END("decoder configure end");
    return true;
}

ErrorCode VideoAsyncDecoderFilter::ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta)
{
    MEDIA_LOG_D("video decoder configure called");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(SetVideoDecoderFormat(meta), "Set video decoder format fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(AllocateOutputBuffers(meta), "Alloc output buffers fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigurePlugin(), "Config plugin fail");
    return ErrorCode::SUCCESS;
}

ErrorCode VideoAsyncDecoderFilter::AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta)
{
    uint32_t bufferCnt = 0;
    if (GetPluginParameterLocked(Tag::REQUIRED_OUT_BUFFER_CNT, bufferCnt) != ErrorCode::SUCCESS) {
        bufferCnt = DEFAULT_OUT_BUFFER_POOL_SIZE;
    }

    // 每次重新创建bufferPool
    outBufPool_ = std::make_shared<BufferPool<AVBuffer>>(bufferCnt);
    // YUV420: size = stride * height * 1.5
    uint32_t bufferSize = 0;
    uint32_t stride = Plugin::AlignUp(vdecFormat_.width, VIDEO_ALIGN_SIZE);
    if (vdecFormat_.format == Plugin::VideoPixelFormat::YUV420P ||
        vdecFormat_.format == Plugin::VideoPixelFormat::NV21 ||
        vdecFormat_.format == Plugin::VideoPixelFormat::NV12) {
        bufferSize = static_cast<uint32_t>(Plugin::AlignUp(stride, VIDEO_ALIGN_SIZE) *
                                           Plugin::AlignUp(vdecFormat_.height, VIDEO_ALIGN_SIZE) * VIDEO_PIX_DEPTH);
        MEDIA_LOG_D("Output buffer size: " PUBLIC_LOG "u", bufferSize);
    } else {
        // need to check video sink support and calc buffer size
        MEDIA_LOG_E("Unsupported video pixel format: " PUBLIC_LOG "u", vdecFormat_.format);
        return ErrorCode::ERROR_UNIMPLEMENTED;
    }

    std::shared_ptr<Allocator> outAllocator = DecideOutPutAllocator();
    if (outAllocator == nullptr) {
        MEDIA_LOG_I("plugin doest not support out allocator, using framework allocator");
        outBufPool_->Init(bufferSize, Plugin::BufferMetaType::VIDEO);
    } else {
        MEDIA_LOG_I("using plugin output allocator");
        for (size_t cnt = 0; cnt < bufferCnt; cnt++) {
            auto buf = CppExt::make_unique<AVBuffer>(Plugin::BufferMetaType::VIDEO);
            buf->AllocMemory(outAllocator, bufferSize);
            outBufPool_->Append(std::move(buf));
        }
    }
    return ErrorCode::SUCCESS;
}

ErrorCode VideoAsyncDecoderFilter::SetVideoDecoderFormat(const std::shared_ptr<const Plugin::Meta>& meta)
{
    if (!meta->GetData<Plugin::VideoPixelFormat>(Plugin::MetaID::VIDEO_PIXEL_FORMAT, vdecFormat_.format)) {
        MEDIA_LOG_E("Get video pixel format fail");
        return ErrorCode::ERROR_INVALID_PARAMETER_VALUE;
    }
    if (!meta->GetUint32(Plugin::MetaID::VIDEO_WIDTH, vdecFormat_.width)) {
        MEDIA_LOG_E("Get video width fail");
        return ErrorCode::ERROR_INVALID_PARAMETER_VALUE;
    }
    if (!meta->GetUint32(Plugin::MetaID::VIDEO_HEIGHT, vdecFormat_.height)) {
        MEDIA_LOG_E("Get video width height");
        return ErrorCode::ERROR_INVALID_PARAMETER_VALUE;
    }
    // Optional: codec extra data
    if (!meta->GetData<std::vector<uint8_t>>(Plugin::MetaID::MEDIA_CODEC_CONFIG, vdecFormat_.codecConfig)) {
        MEDIA_LOG_D("Do not have codec extra data");
    }
    return ErrorCode::SUCCESS;
}

void VideoAsyncDecoderFilter::HandleOneFrame(const std::shared_ptr<AVBuffer>& data)
{
    MEDIA_LOG_D("HandleOneFrame called");
    Plugin::Status status = Plugin::Status::OK;
    do {
        status = plugin_->QueueInputBuffer(data, 0);
        if (status == Plugin::Status::OK) {
            break;
        }
        MEDIA_LOG_D("Send data to plugin error: " PUBLIC_LOG "d", ret);
        OSAL::SleepFor(DEFAULT_TRY_DECODE_TIME);
    } while (true);
    MEDIA_LOG_D("HandleOneFrame finished");
}

ErrorCode VideoAsyncDecoderFilter::ConfigurePluginParams()
{
    if (SetPluginParameterLocked(Tag::VIDEO_WIDTH, vdecFormat_.width) != ErrorCode::SUCCESS) {
        MEDIA_LOG_W("Set width to plugin fail");
        return ErrorCode::ERROR_UNKNOWN;
    }
    if (SetPluginParameterLocked(Tag::VIDEO_HEIGHT, vdecFormat_.height) != ErrorCode::SUCCESS) {
        MEDIA_LOG_W("Set height to plugin fail");
        return ErrorCode::ERROR_UNKNOWN;
    }
    if (SetPluginParameterLocked(Tag::VIDEO_PIXEL_FORMAT, vdecFormat_.format) != ErrorCode::SUCCESS) {
        MEDIA_LOG_W("Set pixel format to plugin fail");
        return ErrorCode::ERROR_UNKNOWN;
    }
    // Optional: codec extra data
    if (vdecFormat_.codecConfig.size() > 0) {
        if (SetPluginParameterLocked(Tag::MEDIA_CODEC_CONFIG, std::move(vdecFormat_.codecConfig)) !=
            ErrorCode::SUCCESS) {
            MEDIA_LOG_W("Set bitrate to plugin fail");
        }
    }
    MEDIA_LOG_D("ConfigurePluginParams success, mime: " PUBLIC_LOG "s, width: " PUBLIC_LOG "u, height: "
                        PUBLIC_LOG "u, format: " PUBLIC_LOG "u",
                vdecFormat_.mime.c_str(), vdecFormat_.width, vdecFormat_.height, vdecFormat_.format);
    return ErrorCode::SUCCESS;
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif