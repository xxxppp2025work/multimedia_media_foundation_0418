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

#include "sync_codec_filter.h"
#include "common/plugin_utils.h"
#include "factory/filter_factory.h"
#include "filters/common/dump_buffer.h"
#include "osal/utils/util.h"
#include "plugin_attr_desc.h"
#include "plugin/common/plugin_audio_tags.h"
#include "plugin/core/plugin_manager.h"
#include "utils/steady_clock.h"
#include "utils/constants.h"

namespace OHOS {
namespace Media {
namespace Pipeline {

SyncCodecFilter::SyncCodecFilter(const std::string &name): CodecFilterBase(name)
{
    MEDIA_LOG_D("sync codec ctor called");
    MEDIA_LOG_I("ThreadMode: SYNC");
}

SyncCodecFilter::~SyncCodecFilter()
{
    MEDIA_LOG_D("sync codec dtor called");
}

bool SyncCodecFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta)
{
    PROFILE_BEGIN("sync codec configure begin");
    bool ret = CodecFilterBase::Configure(inPort, upstreamMeta);
    PROFILE_END("sync codec configure end");
    return ret;
}

ErrorCode SyncCodecFilter::ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta)
{
    return CodecFilterBase::ConfigureToStartPluginLocked(meta);
}

ErrorCode SyncCodecFilter::ConfigurePlugin()
{
    FAIL_RETURN_MSG(
        TranslatePluginStatus(plugin_->SetParameter(Tag::THREAD_MODE, Plugin::ThreadMode::SYNC)),
        "Set plugin threadMode fail");
    return CodecFilterBase::ConfigurePlugin();
}

ErrorCode SyncCodecFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
{
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED && state_ != FilterState::RUNNING) {
        MEDIA_LOG_W("pushing data to decoder when state is " PUBLIC_LOG_D32, static_cast<int>(state_.load()));
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    if (isFlushing_) {
        MEDIA_LOG_I("sync codec is flushing, discarding this data from port " PUBLIC_LOG_S, inPort.c_str());
        return ErrorCode::SUCCESS;
    }
    DUMP_BUFFER2FILE("decoder_input.data", buffer);
    const static int8_t maxRetryCnt = 3; // max retry times of handling one frame
    ErrorCode handleFrameRes;
    int8_t retryCnt = 0;
    do {
        handleFrameRes = HandleFrame(buffer);
        while (FinishFrame() == ErrorCode::SUCCESS) {
            MEDIA_LOG_D("finish frame");
        }
        retryCnt++;
        if (retryCnt >= maxRetryCnt) { // if retry cnt exceeds we will drop this frame
            break;
        }
        // if timed out or returns again we should try again
    } while (handleFrameRes == ErrorCode::ERROR_TIMED_OUT || handleFrameRes == ErrorCode::ERROR_AGAIN);
    return ErrorCode::SUCCESS;
}

ErrorCode SyncCodecFilter::Stop()
{
    MEDIA_LOG_D("SyncCodecFilter stop start.");
    ErrorCode errorCode = CodecFilterBase::Stop();
    outBufPool_.reset();
    MEDIA_LOG_D("SyncCodecFilter stop end.");
    return errorCode;
}

ErrorCode SyncCodecFilter::HandleFrame(const std::shared_ptr<AVBuffer>& buffer)
{
    MEDIA_LOG_D("HandleFrame called");
    auto ret = TranslatePluginStatus(plugin_->QueueInputBuffer(buffer, 0));
    if (ret != ErrorCode::SUCCESS && ret != ErrorCode::ERROR_TIMED_OUT) {
        MEDIA_LOG_E("Queue input buffer to plugin fail: " PUBLIC_LOG_D32, CppExt::to_underlying(ret));
    }
    return ret;
}

ErrorCode SyncCodecFilter::FinishFrame()
{
    MEDIA_LOG_D("begin finish frame");
    auto outBuffer = outBufPool_->AllocateAppendBufferNonBlocking();
    if (outBuffer == nullptr) {
        MEDIA_LOG_E("Get out buffer from buffer pool fail");
        return ErrorCode::ERROR_NO_MEMORY;
    }
    outBuffer->Reset();
    auto status = plugin_->QueueOutputBuffer(outBuffer, 0);
    if (status != Plugin::Status::OK && status != Plugin::Status::END_OF_STREAM) {
        if (status != Plugin::Status::ERROR_NOT_ENOUGH_DATA) {
            MEDIA_LOG_E("Queue output buffer to plugin fail: " PUBLIC_LOG_D32, static_cast<int32_t>((status)));
        }
    }
    MEDIA_LOG_D("sync end finish frame");
    return TranslatePluginStatus(status);
}

void SyncCodecFilter::OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output)
{
    MEDIA_LOG_D("begin");
    FALSE_RETURN(output != nullptr);

    // push to port
    auto oPort = outPorts_[0];
    if (oPort->GetWorkMode() == WorkMode::PUSH) {
        DUMP_BUFFER2FILE("decoder_output.data", output);
        oPort->PushData(output, -1);
    } else {
        MEDIA_LOG_W("decoder out port works in pull mode");
    }

    // 释放buffer 如果没有被缓存使其回到buffer pool 如果被sink缓存 则从buffer pool拿其他的buffer
    std::const_pointer_cast<Plugin::Buffer>(output).reset();
    MEDIA_LOG_D("end");
}
} // Pipeline
} // Media
} // OHOS
