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

#include "async_codec_filter.h"
#include "filters/common/dump_buffer.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "osal/utils/util.h"
#include "plugin/common/surface_allocator.h"
#include "utils/steady_clock.h"


namespace OHOS {
namespace Media {
namespace Pipeline {
static int32_t RETRY_TIMES = 3;
static uint32_t DEFAULT_TRY_DECODE_TIME = 10;
const uint32_t DEFAULT_OUT_BUFFER_POOL_SIZE_VIDEO = 8;

AsyncCodecFilter::AsyncCodecFilter(const std::string &name): CodecFilterBase(name)
{
    MEDIA_LOG_D("Async codec ctor called");
}

AsyncCodecFilter::~AsyncCodecFilter()
{
    MEDIA_LOG_D("Async codec dtor called");
    if (plugin_) {
        plugin_->Stop();
        plugin_->Deinit();
    }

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

ErrorCode AsyncCodecFilter::Start()
{
    MEDIA_LOG_I("Async codec start called");
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED) {
        MEDIA_LOG_W("call decoder start() when state is not ready or working");
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    MEDIA_LOG_I("Thread mode: Async");
    return FilterBase::Start();
}

ErrorCode AsyncCodecFilter::Prepare()
{
    MEDIA_LOG_I("Async codec prepare called");
    if (state_ != FilterState::INITIALIZED) {
        MEDIA_LOG_W("decoder filter is not in init state");
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    if (!handleFrameTask_) {
        handleFrameTask_ = std::make_shared<OHOS::Media::OSAL::Task>("decHandleFrameThread");
        handleFrameTask_->RegisterHandler([this] { HandleFrame(); });
    }
    if (!pushTask_) {
        pushTask_ = std::make_shared<OHOS::Media::OSAL::Task>("decPushThread");
        pushTask_->RegisterHandler([this] { FinishFrame(); });
    }
    auto err = FilterBase::Prepare();
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(err, "Async codec prepare error because of filter base prepare error");
    return ErrorCode::SUCCESS;
}

bool AsyncCodecFilter::Negotiate(const std::string& inPort,
                                        const std::shared_ptr<const Plugin::Capability>& upstreamCap,
                                        Plugin::Capability& negotiatedCap,
                                        const Plugin::TagMap& upstreamParams,
                                        Plugin::TagMap& downstreamParams)
{
    PROFILE_BEGIN("audio/video async codec negotiate start");
    FALSE_RET_V_MSG_W(state_ == FilterState::PREPARING, false, "filter is not preparing when negotiate");
    auto targetOutPort = GetRouteOutPort(inPort);
    FALSE_RET_V_MSG_W(targetOutPort != nullptr, false, "decoder outPort is not found");
    std::shared_ptr<Plugin::PluginInfo> selectedPluginInfo = nullptr;
    bool atLeastOutCapMatched = false;
    auto candidatePlugins = FindAvailablePlugins(*upstreamCap, Plugin::PluginType::CODEC);
    // video need to get the max buffer num from plugin capability when use hdi as codec plugin interfaces
    Plugin::TagMap proposeParams = upstreamParams;
    proposeParams.insert({Plugin::Tag::VIDEO_MAX_SURFACE_NUM,
                          static_cast<uint32_t>(DEFAULT_OUT_BUFFER_POOL_SIZE_VIDEO)});
    for (const auto& candidate : candidatePlugins) {
        FALSE_LOG_MSG_E(!candidate.first->outCaps.empty(),
                        "plugin " PUBLIC_LOG_S " has no out caps", candidate.first->name.c_str());
        for (const auto& outCap : candidate.first->outCaps) { // each codec plugin should have at least one out cap
            if (outCap.keys.count(Capability::Key::AUDIO_SAMPLE_FORMAT) == 0) {
                MEDIA_LOG_W("decoder plugin must specify sample format in out caps");
                continue;
            }
            auto thisOut = std::make_shared<Plugin::Capability>();
            if (!MergeCapabilityKeys(*upstreamCap, outCap, *thisOut)) {
                MEDIA_LOG_W("one of out cap of plugin " PUBLIC_LOG_S " mismatch upstream cap",
                            candidate.first->name.c_str());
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
    PROFILE_END("audio/video decoder negotiate end");
    return res;
}

bool AsyncCodecFilter::Configure(const std::string &inPort, const std::shared_ptr<const Plugin::Meta> &upstreamMeta)
{
    PROFILE_BEGIN("Async codec configure begin");
    MEDIA_LOG_I("receive upstream meta " PUBLIC_LOG_S, Meta2String(*upstreamMeta).c_str());
    FALSE_RET_V_MSG_E(plugin_ != nullptr && pluginInfo_ != nullptr, false,
                      "can't configure decoder when no plugin available");
    if (upstreamMeta->GetString(Plugin::MetaID::MIME, vdecFormat_.mime)) {
        MEDIA_LOG_D("mime: " PUBLIC_LOG "s", vdecFormat_.mime.c_str());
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
    MEDIA_LOG_I("audio decoder send EVENT_READY");
    PROFILE_END("Audio decoder configure end");
    return true;
}
std::shared_ptr<Allocator> AsyncCodecFilter::DecideOutPutAllocator()
{
#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)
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

ErrorCode AsyncCodecFilter::PushData(const std::string &inPort, const AVBufferPtr& buffer, int64_t offset)
{
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED && state_ != FilterState::RUNNING) {
        MEDIA_LOG_W("pushing data to decoder when state is " PUBLIC_LOG "d", static_cast<int>(state_.load()));
        return ErrorCode::ERROR_INVALID_OPERATION;
    }
    if (isFlushing_) {
        MEDIA_LOG_I("decoder is flushing, discarding this data from port " PUBLIC_LOG "s", inPort.c_str());
        return ErrorCode::SUCCESS;
    }

    DUMP_BUFFER2FILE("decoder_input.data", buffer);

    inBufQue_->Push(buffer);
    return ErrorCode::SUCCESS;
}

void AsyncCodecFilter::FlushStart()
{
    MEDIA_LOG_D("FlushStart entered.");
    isFlushing_ = true;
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
    if (plugin_ != nullptr) {
        auto err = TranslatePluginStatus(plugin_->Flush());
        if (err != ErrorCode::SUCCESS) {
            MEDIA_LOG_E("decoder plugin flush error");
        }
    }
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

ErrorCode AsyncCodecFilter::Stop()
{
    MEDIA_LOG_I("AudioDecoderFilter stop start.");
    // 先改变底层状态 然后停掉上层线程 否则会产生死锁
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Flush()), "Flush plugin fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Stop()), "Stop plugin fail");
    outBufQue_->SetActive(false);
    pushTask_->Pause();

    inBufQue_->SetActive(false);
    if (handleFrameTask_) {
        handleFrameTask_->Pause();
    }
    outBufPool_.reset();
    MEDIA_LOG_I("AudioDecoderFilter stop end.");
    return FilterBase::Stop();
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

void AsyncCodecFilter::HandleOneFrame(const std::shared_ptr<AVBuffer>& data)
{
    MEDIA_LOG_D("HandleOneFrame called");
    Plugin::Status status = Plugin::Status::OK;
    int32_t retryCnt = 0;
    do {
        status = plugin_->QueueInputBuffer(data, 0);
        if (status == Plugin::Status::OK) {
            break;
        }
        if (status == Plugin::Status::ERROR_TIMED_OUT) {
            MEDIA_LOG_I("queue input buffer timeout, will retry");
        }
        retryCnt++;
        if (retryCnt <= RETRY_TIMES) {
            OSAL::SleepFor(DEFAULT_TRY_DECODE_TIME);
        } else {
            break;
        }
        MEDIA_LOG_D("Send data to plugin error: " PUBLIC_LOG "d", ret);
    } while (true);
    if (status != Plugin::Status::OK) {
        MEDIA_LOG_W("queue input buffer with error %d, ignore this buffer", status);
    }
    MEDIA_LOG_D("HandleOneFrame finished");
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
        ptr.reset(); // 释放buffer 如果没有被缓存使其回到buffer pool 如果被sink缓存 则从buffer pool拿其他的buffer
        auto oPtr = outBufPool_->AllocateBuffer();
        if (oPtr != nullptr) {
            oPtr->Reset();
            plugin_->QueueOutputBuffer(oPtr, 0);
        }
    }
    MEDIA_LOG_D("Async end finish frame");
}

ErrorCode AsyncCodecFilter::ConfigureVideoPluginParams()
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

ErrorCode AsyncCodecFilter::ConfigurePlugin()
{
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetCallback(this)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetDataCallback(this)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->SetParameter(Tag::THREAD_MODE, threadMode_)),
                                   "Set plugin callback fail");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(ConfigureVideoPluginParams(), "Configure plugin params error");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(QueueAllBufferInPoolToPluginLocked(), "Configure plugin output buffers error");
    RETURN_ERR_MESSAGE_LOG_IF_FAIL(TranslatePluginStatus(plugin_->Prepare()), "Prepare plugin fail");
    return TranslatePluginStatus(plugin_->Start());
}

void AsyncCodecFilter::OnInputBufferDone(const std::shared_ptr<Plugin::Buffer>& input)
{
    MEDIA_LOG_D("AsyncCodecFilter::OnInputBufferDone");
}

void AsyncCodecFilter::OnOutputBufferDone(const std::shared_ptr<Plugin::Buffer>& output)
{
    outBufQue_->Push(output);
}
} // Pipeline
} // Media
} // OHOS