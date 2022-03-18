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

#include "async_codec_filter.h"
#include "common/plugin_utils.h"
#include "factory/filter_factory.h"
#include "filters/common/dump_buffer.h"
#include "osal/utils/util.h"
#include "plugin/common/surface_allocator.h"
#include "utils/steady_clock.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
constexpr uint32_t DEFAULT_TRY_DECODE_TIME = 10;

AsyncCodecFilter::AsyncCodecFilter(const std::string &name): CodecFilterBase(name)
{
    MEDIA_LOG_D("Async codec ctor called");
    MEDIA_LOG_I("ThreadMode: ASYNC");
}

AsyncCodecFilter::~AsyncCodecFilter()
{
    MEDIA_LOG_D("Async codec dtor called");
    // 先停止线程 然后释放bufferQ 如果顺序反过来 可能导致线程访问已经释放的锁
    if (handleFrameTask_) {
        handleFrameTask_->Stop();
        handleFrameTask_.reset();
    }
    if (pushTask_ != nullptr) {
        pushTask_->Stop();
        pushTask_.reset();
    }
    if (outBufQue_) {
        outBufQue_->SetActive(false);
        outBufQue_.reset();
    }
    if (inBufQue_) {
        inBufQue_->SetActive(false);
        inBufQue_.reset();
    }
}

ErrorCode AsyncCodecFilter::QueueAllBufferInPoolToPluginLocked()
{
    ErrorCode err = ErrorCode::SUCCESS;
    while (!outBufPool_->Empty()) {
        auto ptr = outBufPool_->AllocateBuffer();
        if (ptr == nullptr) {
            MEDIA_LOG_W("cannot allocate buffer in buffer pool");
            continue;
        }
        err = TranslatePluginStatus(plugin_->QueueOutputBuffer(ptr, -1));
        if (err != ErrorCode::SUCCESS) {
            MEDIA_LOG_E("queue output buffer error");
        }
    }
    return err;
}

bool AsyncCodecFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta)
{
    PROFILE_BEGIN("async codec configure begin");
    bool ret = CodecFilterBase::Configure(inPort, upstreamMeta);
    if (handleFrameTask_) {
        handleFrameTask_->Start();
    }
    if (pushTask_) {
        pushTask_->Start();
    }
    PROFILE_END("async codec configure end");
    return ret;
}

ErrorCode AsyncCodecFilter::ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta)
{
    return CodecFilterBase::ConfigureToStartPluginLocked(meta);
}

ErrorCode AsyncCodecFilter::ConfigurePlugin()
{
    FAIL_RETURN_MSG(
        TranslatePluginStatus(plugin_->SetParameter(Tag::THREAD_MODE, Plugin::ThreadMode::ASYNC)),
        "Set plugin threadMode fail");
    FAIL_RETURN_MSG(QueueAllBufferInPoolToPluginLocked(), "Configure plugin output buffers error");
    return CodecFilterBase::ConfigurePlugin();
}

ErrorCode AsyncCodecFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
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
    inBufQue_->Push(buffer);
    return ErrorCode::SUCCESS;
}

ErrorCode AsyncCodecFilter::Stop()
{
    MEDIA_LOG_D("AsyncCodecFilter stop start.");
    // 先改变底层状态 然后停掉上层线程 否则会产生死锁
    ErrorCode errorCode = CodecFilterBase::Stop();
    outBufQue_->SetActive(false);
    pushTask_->Pause();
    inBufQue_->SetActive(false);
    if (handleFrameTask_) {
        handleFrameTask_->Pause();
    }
    outBufPool_.reset();
    MEDIA_LOG_D("AsyncCodecFilter stop end.");
    return errorCode;
}

void AsyncCodecFilter::HandleFrame()
{
    MEDIA_LOG_D("HandleFrame called");
    auto oneBuffer = inBufQue_->Pop();
    if (oneBuffer == nullptr) {
        MEDIA_LOG_W("decoder find nullptr in esBufferQ");
        return;
    }
    HandleOneFrame(oneBuffer);
    MEDIA_LOG_D("HandleFrame finished");
}

void AsyncCodecFilter::FinishFrame()
{
    MEDIA_LOG_D("Async begin finish frame");

    // get buffer from plugin
    auto ptr = outBufQue_->Pop();
    if (ptr) {
        // push to port
        auto oPort = outPorts_[0];
        if (oPort->GetWorkMode() == WorkMode::PUSH) {
            oPort->PushData(ptr, -1);
        } else {
            MEDIA_LOG_W("decoder out port works in pull mode");
        }

        // 释放buffer 如果没有被缓存使其回到buffer pool 如果被sink缓存 则从buffer pool拿其他的buffer
        ptr.reset();
        auto oPtr = outBufPool_->AllocateBuffer();
        if (oPtr != nullptr) {
            oPtr->Reset();
            plugin_->QueueOutputBuffer(oPtr, 0);
        }
    }
    MEDIA_LOG_D("Async end finish frame");
}

void AsyncCodecFilter::HandleOneFrame(const std::shared_ptr<OHOS::Media::AVBuffer>& data)
{
    MEDIA_LOG_D("HandleOneFrame called");
    Plugin::Status status = Plugin::Status::OK;
    do {
        status = plugin_->QueueInputBuffer(data, 0);
        if (status == Plugin::Status::OK || status == Plugin::Status::END_OF_STREAM) {
            break;
        }
        MEDIA_LOG_D("Send data to plugin error: " PUBLIC_LOG_D32, status);
        OSAL::SleepFor(DEFAULT_TRY_DECODE_TIME);
    } while (true);
    MEDIA_LOG_D("HandleOneFrame finished");
}

void AsyncCodecFilter::FlushStart()
{
    MEDIA_LOG_D("FlushStart entered.");
    if (inBufQue_) {
        inBufQue_->SetActive(false);
    }
    if (handleFrameTask_) {
        handleFrameTask_->PauseAsync();
    }
    if (outBufQue_) {
        outBufQue_->SetActive(false);
    }
    if (pushTask_) {
        pushTask_->PauseAsync();
    }
    CodecFilterBase::FlushStart();
    MEDIA_LOG_D("FlushStart exit.");
}

void AsyncCodecFilter::FlushEnd()
{
    MEDIA_LOG_I("FlushEnd entered");
    isFlushing_ = false;
    if (inBufQue_) {
        inBufQue_->SetActive(true);
    }
    if (handleFrameTask_) {
        handleFrameTask_->Start();
    }
    if (outBufQue_) {
        outBufQue_->SetActive(true);
    }
    if (pushTask_) {
        pushTask_->Start();
    }
    if (plugin_) {
        QueueAllBufferInPoolToPluginLocked();
    }
}

ErrorCode AsyncCodecFilter::Prepare()
{
    MEDIA_LOG_I("Async codec prepare called.");
    if (!outBufQue_) {
        outBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("asyncDecFilterOutBufQue", GetOutBufferPoolSize());
    } else {
        outBufQue_->SetActive(true);
    }
    if (!inBufQue_) {
        inBufQue_ = std::make_shared<BlockingQueue<AVBufferPtr>>("asyncDecFilterInBufQue", GetInBufferPoolSize());
    } else {
        inBufQue_->SetActive(true);
    }
    if (!handleFrameTask_) {
        handleFrameTask_ = std::make_shared<OSAL::Task>("decHandleFrameThread");
        handleFrameTask_->RegisterHandler([this] { HandleFrame(); });
    }
    if (!pushTask_) {
        pushTask_ = std::make_shared<OSAL::Task>("decPushThread");
        pushTask_->RegisterHandler([this] { FinishFrame(); });
    }
    return CodecFilterBase::Prepare();
}

void AsyncCodecFilter::OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output)
{
    outBufQue_->Push(output);
}
} // Pipeline
} // Media
} // OHOS