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
#include "foundation/cpp_ext/memory_ext.h"
#include "factory/filter_factory.h"
#include "filters/common/dump_buffer.h"
#include "osal/utils/util.h"
#include "plugin_attr_desc.h"
#include "plugin/common/plugin_audio_tags.h"
#include "plugin/core/plugin_manager.h"
#include "utils/steady_clock.h"
#include "utils/constants.h"

namespace {
constexpr int32_t MAX_OUT_DECODED_DATA_SIZE_PER_FRAME = 20 * 1024; // 20kB
};

namespace OHOS {
namespace Media {
namespace Pipeline {
SyncCodecFilter::SyncCodecFilter(const std::string &name): CodecFilterBase(name)
{
    MEDIA_LOG_D("sync codec ctor called");
}

SyncCodecFilter::~SyncCodecFilter()
{
    MEDIA_LOG_D("sync codec dtor called");
    if (plugin_) {
        plugin_->Stop();
        plugin_->Deinit();
    }
}

ErrorCode SyncCodecFilter::Start()
{
    MEDIA_LOG_I("sync codec start called");
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED) {
        MEDIA_LOG_W("call decoder start() when state is not ready or working");
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    MEDIA_LOG_I("Thread mode: Sync");
    return FilterBase::Start();
}

ErrorCode SyncCodecFilter::Prepare()
{
    MEDIA_LOG_I("sync codec prepare called");
    if (state_ != FilterState::INITIALIZED) {
        MEDIA_LOG_W("decoder filter is not in init state");
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    auto err = FilterBase::Prepare();
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(err, "sync codec prepare error because of filter base prepare error");
    return ErrorCode::SUCCESS;
}

Plugin::TagMap SyncCodecFilter::GetNegotiateParams(const Plugin::TagMap& upstreamParams)
{
    return upstreamParams;
}

bool SyncCodecFilter::Negotiate(const std::string& inPort,
                                const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                                Plugin::Capability& negotiatedCap,
                                const Plugin::TagMap& upstreamParams,
                                Plugin::TagMap& downstreamParams)
{
    PROFILE_BEGIN("sync codec negotiate start");
    FALSE_RET_V_MSG_W(state_ == FilterState::PREPARING, false, "filter is not preparing when negotiate");
    auto targetOutPort = GetRouteOutPort(inPort);
    FALSE_RET_V_MSG_W(targetOutPort != nullptr, false, "decoder outPort is not found");
    std::shared_ptr<Plugin::PluginInfo> selectedPluginInfo = nullptr;
    bool atLeastOutCapMatched = false;
    auto candidatePlugins = FindAvailablePlugins(*upstreamCap, Plugin::PluginType::CODEC);

    Plugin::TagMap proposeParams = GetNegotiateParams(upstreamParams);
    for (const auto& candidate : candidatePlugins) {
        FALSE_LOG_MSG_E(!candidate.first->outCaps.empty(),
                        "plugin " PUBLIC_LOG_S " has no out caps", candidate.first->name.c_str());
        for (const auto& outCap : candidate.first->outCaps) { // each codec plugin should have at least one out cap
            auto thisOut = std::make_shared<Plugin::Capability>();
            if (!MergeCapabilityKeys(*upstreamCap, outCap, *thisOut)) {
                MEDIA_LOG_W("one cap of plugin " PUBLIC_LOG_S " mismatch upstream cap", candidate.first->name.c_str());
                continue;
            }
            atLeastOutCapMatched = true;
            thisOut->mime = outCap.mime;
            if (targetOutPort->Negotiate(thisOut, capNegWithDownstream_, proposeParams, downstreamParams)) {
                capNegWithUpstream_ = candidate.second;
                selectedPluginInfo = candidate.first;
                sinkParams_ = downstreamParams;
                MEDIA_LOG_I("use plugin " PUBLIC_LOG_S, candidate.first->name.c_str());
                MEDIA_LOG_I("neg upstream cap " PUBLIC_LOG_S, Capability2String(capNegWithUpstream_).c_str());
                MEDIA_LOG_I("neg downstream cap " PUBLIC_LOG_S, Capability2String(capNegWithDownstream_).c_str());
                break;
            }
        }
        if (selectedPluginInfo != nullptr) { // select the first one
            break;
        }
    }
    FALSE_RET_V_MSG_E(atLeastOutCapMatched && selectedPluginInfo != nullptr, false,
        "can't find available decoder plugin with " PUBLIC_LOG_S, Capability2String(*upstreamCap).c_str());
    auto res = UpdateAndInitPluginByInfo<Plugin::Codec>(plugin_, pluginInfo_, selectedPluginInfo,
        [](const std::string& name)-> std::shared_ptr<Plugin::Codec> {
                return Plugin::PluginManager::Instance().CreateCodecPlugin(name);
        });
    PROFILE_END("sync codec negotiate end");
    return res;
}

bool SyncCodecFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta)
{
    PROFILE_BEGIN("sync codec configure begin");
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    FALSE_RET_V_MSG_E(plugin_ != nullptr && pluginInfo_ != nullptr, false,
                      "can't configure decoder when no plugin available");

    auto thisMeta = std::make_shared<Plugin::Meta>();
    FALSE_RET_V_MSG_E(MergeMetaWithCapability(*upstreamMeta, capNegWithDownstream_, *thisMeta), false,
                      "can't configure decoder plugin since meta is not compatible with negotiated caps");
    auto targetOutPort = GetRouteOutPort(inPort);
    FALSE_RET_V_MSG_E(targetOutPort != nullptr, false, "encoder out port is not found");
    FALSE_RET_V_MSG_E(targetOutPort->Configure(thisMeta), false, "fail to configure downstream");
    auto err = ConfigureToStartPluginLocked(thisMeta);
    if (err != ErrorCode::SUCCESS) {
        MEDIA_LOG_E("sync codec configure error");
        OnEvent({name_, EventType::EVENT_ERROR, err});
        return false;
    }

    state_ = FilterState::READY;
    OnEvent({name_, EventType::EVENT_READY});
    MEDIA_LOG_I("sync codec send EVENT_READY");
    PROFILE_END("sync codec configure end");
    return true;
}

std::shared_ptr<Allocator> SyncCodecFilter::GetAllocator()
{
    return plugin_->GetAllocator();
}

ErrorCode SyncCodecFilter::ConfigureToStartPluginLocked(const std::shared_ptr<const Plugin::Meta>& meta)
{
    MEDIA_LOG_D("sync codec configure called");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigPluginWithMeta(*plugin_, *meta), "configure decoder plugin error");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(AllocateOutputBuffers(meta), "Alloc output buffers fail");
	RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigurePlugin(), "Config plugin fail");
    return ErrorCode::SUCCESS;
}

ErrorCode SyncCodecFilter::ConfigurePlugin()
{
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetCallback(this)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetDataCallback(this)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetParameter(Tag::THREAD_MODE, Plugin::ThreadMode::SYNC)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Prepare()), "Prepare plugin fail");
    return TranslatePluginStatus(plugin_->Start());
}

ErrorCode SyncCodecFilter::AllocateOutputBuffers(const std::shared_ptr<const Plugin::Meta>& meta)
{
    uint32_t bufferCnt = 0;
    if (GetPluginParameterLocked(Tag::REQUIRED_OUT_BUFFER_CNT, bufferCnt) != ErrorCode::SUCCESS) {
        bufferCnt = GetOutBufferPoolSize();
    }

    // 每次重新创建bufferPool
    outBufPool_ = std::make_shared<BufferPool<AVBuffer>>(bufferCnt);
    uint32_t bufferSize = CalculateBufferSize(meta);
    if (bufferSize == 0) {
        bufferSize = MAX_OUT_DECODED_DATA_SIZE_PER_FRAME;
    }
    std::shared_ptr<Allocator> outAllocator = GetAllocator();
    if (outAllocator == nullptr) {
        MEDIA_LOG_I("plugin doest not support out allocator, using framework allocator");
        outBufPool_->Init(bufferSize, bufferMetaType_);
    } else {
        MEDIA_LOG_I("using plugin output allocator");
        for (size_t cnt = 0; cnt < bufferCnt; cnt++) {
            auto buf = CppExt::make_unique<AVBuffer>(bufferMetaType_);
            buf->AllocMemory(outAllocator, bufferSize);
            outBufPool_->Append(std::move(buf));
        }
    }
    return ErrorCode::SUCCESS;
}

ErrorCode SyncCodecFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
{
    const static int8_t maxRetryCnt = 3; // max retry times of handling one frame
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED && state_ != FilterState::RUNNING) {
        MEDIA_LOG_W("pushing data to decoder when state is " PUBLIC_LOG_D32, static_cast<int>(state_.load()));
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    if (isFlushing_) {
        MEDIA_LOG_I("sync codec is flushing, discarding this data from port " PUBLIC_LOG_S, inPort.c_str());
        return ErrorCode::SUCCESS;
    }

    DUMP_BUFFER2FILE("decoder_input.data", buffer);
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

void SyncCodecFilter::FlushStart()
{
    MEDIA_LOG_D("FlushStart entered.");
    isFlushing_ = true;
    if (plugin_ != nullptr) {
        auto err = TranslatePluginStatus(plugin_->Flush());
        if (err != ErrorCode::SUCCESS) {
            MEDIA_LOG_E("sync codec plugin flush error");
        }
    }
    MEDIA_LOG_D("FlushStart exit.");
}

void SyncCodecFilter::FlushEnd()
{
    MEDIA_LOG_I("FlushEnd entered");
    isFlushing_ = false;
}

ErrorCode SyncCodecFilter::Stop()
{
    MEDIA_LOG_D("SyncCodecFilter stop start.");

    // 先改变底层状态 然后停掉上层线程 否则会产生死锁
	RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Flush()), "Flush plugin fail");
	RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Stop()), "Stop plugin fail");
    outBufPool_.reset();
    MEDIA_LOG_D("SyncCodecFilter stop end.");
    return FilterBase::Stop();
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



void SyncCodecFilter::OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input)
{
    MEDIA_LOG_D("SyncCodecFilter::OnInputBufferDone");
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
