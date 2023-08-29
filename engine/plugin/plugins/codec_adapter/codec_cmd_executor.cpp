/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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
#if defined(VIDEO_SUPPORT)

#define HST_LOG_TAG "CodecCmdExecutor"

#include "codec_cmd_executor.h"
#include "codec_utils.h"
#include "foundation/log.h"
#include "hdf_base.h"
#include "hdi_codec_adapter.h"
#include "OMX_Component.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
CodecCmdExecutor::CodecCmdExecutor(HdiCodecAdapter* adapter, CodecComponentType* component, uint32_t inPortIndex)
    : adapter_(adapter), codecComp_(component), inPortIndex_(inPortIndex)
{
    resultMap_[OMX_CommandStateSet] = OMX_StateInvalid;
    resultMap_[OMX_CommandFlush] = std::pair<Result, Result>{Result::INVALID, Result::INVALID};
    resultMap_[OMX_CommandPortEnable] = std::pair<Result, Result>{Result::INVALID, Result::INVALID};
    resultMap_[OMX_CommandPortDisable] = std::pair<Result, Result>{Result::INVALID, Result::INVALID};
}

Status CodecCmdExecutor::OnEvent(OMX_EVENTTYPE event, EventInfo* info)
{
    MEDIA_LOG_I("OnEvent begin - eEvent: " PUBLIC_LOG_D32 ", nData1: " PUBLIC_LOG_U32 ", nData2: " PUBLIC_LOG_U32,
        static_cast<int>(event), info->data1, info->data2);
    switch (event) {
        case OMX_EventCmdComplete:
            HandleEventCmdComplete(info->data1, info->data2); // data2 indicates a state
            break;
        case OMX_EventPortSettingsChanged:
            HandleEventPortSettingsChanged(info->data1, info->data2);
            break;
        case OMX_EventBufferFlag:
            HandleEventBufferFlag(info->data1, info->data2);
            break;
        case OMX_EventError:
            HandleEventError(info->data1, info->data2);
            break;
        default:
            break;
    }
    MEDIA_LOG_D("OnEvent end");
    return Status::OK;
}

Status CodecCmdExecutor::SendCmd(OMX_COMMANDTYPE cmd, const Plugin::Any& param)
{
    MEDIA_LOG_D("SendCmd Start");
    switch (cmd) {
        case OMX_CommandStateSet: {
            resultMap_[cmd] = OMX_StateInvalid;
            auto ret = HdiSendCommand(codecComp_, cmd,  Plugin::AnyCast<OMX_STATETYPE>(param), 0);
            FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION, "HdiSendCommand failed");
            break;
        }
        case OMX_CommandFlush: {
            uint32_t portIndex;
            if (param.SameTypeWith(typeid(int32_t)) && Plugin::AnyCast<int32_t>(param) == -1) {
                portIndex = static_cast<uint32_t>(-1);
            } else {
                portIndex = Plugin::AnyCast<uint32_t>(param);
            }
            auto ret = HdiSendCommand(codecComp_, cmd, portIndex, 0);
            FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION, "HdiSendCommand failed");
            break;
        }
        case OMX_CommandPortEnable:
        case OMX_CommandPortDisable: {
            auto ret = HdiSendCommand(codecComp_, cmd, Plugin::AnyCast<uint32_t>(param), 0);
            FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION, "HdiSendCommand failed");
            break;
        }
        default:
            break;
    }
    return Status::OK;
}

bool CodecCmdExecutor::WaitCmdResult(OMX_COMMANDTYPE cmd, const Plugin::Any& param)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D("WaitCmdResult lastCmd: " PUBLIC_LOG_D32 ", cmd:" PUBLIC_LOG_D32, lastCmd_,  static_cast<int32_t>(cmd));
    bool result {true};
    static constexpr int32_t timeout = 2000; // ms
    switch (cmd) {
        case OMX_CommandStateSet: {
            cond_.WaitFor(lock, timeout, [&] {
                if (lastCmd_ == -1) {
                    resultMap_[cmd] = OMX_StateInvalid;
                    result = false;
                    return true;
                }
                return Plugin::AnyCast<OMX_STATETYPE>(resultMap_[cmd]) == AnyCast<OMX_STATETYPE>(param);
            });
            return result;
        }
        case OMX_CommandFlush:
        case OMX_CommandPortEnable:
        case OMX_CommandPortDisable: {
            auto portIndex = AnyCast<uint32_t>(param);
            cond_.WaitFor(lock, timeout, [&] {
                auto tempPair = AnyCast<std::pair<Result, Result>>(resultMap_[cmd]);
                if (lastCmd_ == -1) {
                    if (portIndex == inPortIndex_) {
                        resultMap_[cmd] = std::pair<Result, Result>{Result::FAIL, tempPair.second};
                    } else {
                        resultMap_[cmd] = std::pair<Result, Result>{tempPair.second, Result::FAIL};
                    }
                    result = false;
                    return true;
                }
                if (portIndex == inPortIndex_) {
                    if (tempPair.first != Result::INVALID) {
                        resultMap_[cmd] = std::pair<Result, Result>{Result::INVALID, tempPair.second};
                    }
                    return tempPair.first == Result::SUCCESS;
                } else {
                    if (tempPair.second != Result::INVALID) {
                        resultMap_[cmd] = std::pair<Result, Result>{tempPair.second, Result::INVALID};
                    }
                    return tempPair.second == Result::SUCCESS;
                }
            });
            return result;
        }
        default:
            return true;
    }
}

Status CodecCmdExecutor::SetCallback(Callback* cb)
{
    MEDIA_LOG_D("CodecCmdExecutor::SetCallback begin");
    callback_ = cb;
    return Status::OK;
}

void CodecCmdExecutor::HandleEventCmdComplete(uint32_t data1, uint32_t data2)
{
    MEDIA_LOG_D("HandleEventCmdComplete begin");
    OSAL::ScopedLock lock(mutex_);
    auto cmd = static_cast<OMX_COMMANDTYPE>(data1);
    switch (data1) {
        case OMX_CommandStateSet:
            resultMap_[cmd] = static_cast<OMX_STATETYPE>(data2);
            break;
        case OMX_CommandFlush:
        case OMX_CommandPortEnable:
        case OMX_CommandPortDisable: {
            auto tempPair = AnyCast<std::pair<Result, Result>>(resultMap_[cmd]);
            if (data2 == inPortIndex_) {
                resultMap_[cmd] = std::pair<Result, Result>{Result::SUCCESS, tempPair.second};
            } else {
                resultMap_[cmd] = std::pair<Result, Result>{tempPair.second, Result::SUCCESS};
            }
            break;
        }
        default:
            break;
    }
    lastCmd_ = static_cast<int32_t>(cmd);
    cond_.NotifyAll();
    MEDIA_LOG_D("HandelCmdCompleteEvent end");
}

void CodecCmdExecutor::HandleEventPortSettingsChanged(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_I("HandleEventPortSettingsChanged begin");
    OSAL::ScopedLock lock(mutex_);
/*    if (data2 == OMX_IndexParamPortDefinition) {
        GetPortConfigValue(data1, data2);
        if (data1 == 0) {
            MEDIA_LOG_W("InPort setting change, reconfigure.");
            HandleInPortSetChange(data1, data2);
        } else if (data1 == 1) {
            MEDIA_LOG_W("OutPort setting change, reconfigure.");
            HandleOutPortSetChange(data1, data2);
        } else {
            MEDIA_LOG_E("Invalid info->data1.");
        }
    }*/
}

void CodecCmdExecutor::GetPortConfigValue(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("CodecCmdExecutor::GetPortConfigValue.");
    adapter_->outCodecPort_->QueryParam(portParam_);
    adapter_->outBufferCnt_ = portParam_.bufferCount;
    adapter_->outBufferSize_ = portParam_.bufferSize;
    MEDIA_LOG_D("Port setting change: width-" PUBLIC_LOG_U32 ", height-" PUBLIC_LOG_U32
        ", bufferCount-" PUBLIC_LOG_U32 ", bufferSize-" PUBLIC_LOG_U32,
        portParam_.width, portParam_.height, portParam_.bufferCount, portParam_.bufferSize);
}

void CodecCmdExecutor::HandleInPortSetChange(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("CodecCmdExecutor::HandleInPortSetChange not impl yet.");
}

void CodecCmdExecutor::HandleOutPortSetChange(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("CodecCmdExecutor::HandleOutPortSetChange.");

    // OnEvent first call: pause QueueOutputBuffer()
    MEDIA_LOG_D("Start first call OnEvent");
    adapter_->isPortSettingChange_ = true;
    PluginEvent event;
    event.type = PluginEventType::EVENT_PORT_SETTING_CHANGED;
    event.description = "Pause thread";
    callback_->OnEvent(event);
    MEDIA_LOG_D("End first call OnEvent");

    // disable inPort
    auto ret = SendCmd(OMX_CommandPortDisable, inPortIndex_);
    FALSE_LOG(ret == Status::OK);
    auto err = WaitCmdResult(OMX_CommandPortDisable, inPortIndex_);
    FALSE_LOG(err == true);
//    auto ret = HdiSendCommand(codecComp_, OMX_CommandPortDisable, 0, nullptr);
//    FALSE_LOG(ret == HDF_SUCCESS);
    MEDIA_LOG_D("End call HdiSendCommand(OMX_CommandPortDisable inPort)");

    // disable outPort
    auto ret2 = SendCmd(OMX_CommandPortDisable, data1);
    FALSE_LOG(ret2 == Status::OK);
    auto err2 = WaitCmdResult(OMX_CommandPortDisable, data1);
    FALSE_LOG(err2 == true);
//    auto ret2 = HdiSendCommand(codecComp_, OMX_CommandPortDisable, data1, nullptr);
//    FALSE_LOG(ret2 == HDF_SUCCESS);
    MEDIA_LOG_D("End call HdiSendCommand(OMX_CommandPortDisable outPort)");

    MEDIA_LOG_D("Start call inBufPool_->FreeBuffers()");
    auto val = adapter_->inBufPool_->FreeBuffers();
    FALSE_LOG(val == Status::OK);
    MEDIA_LOG_D("End call inBufPool_->FreeBuffers()");

    MEDIA_LOG_D("Start call outBufPool_->FreeBuffers()");
    auto val2 = adapter_->outBufPool_->FreeBuffers();
    FALSE_LOG(val2 == Status::OK);
    MEDIA_LOG_D("End call outBufPool_->FreeBuffers()");
    while (!adapter_->outBufQue_->Empty()) {
        adapter_->outBufQue_->Pop();
    }
    adapter_->outBufQue_.reset();
    adapter_->outBufQue_ = std::make_shared<BlockingQueue<std::shared_ptr<Buffer>>>("hdiAdapterOutQueue",
                                                                                    portParam_.bufferCount);
    MEDIA_LOG_D("End call outBufQue_->Pop()");

    // enable inPort
    auto ret3 = SendCmd(OMX_CommandPortEnable, inPortIndex_);
    FALSE_LOG(ret3 == Status::OK);
    auto err3 = WaitCmdResult(OMX_CommandPortEnable, inPortIndex_);
    FALSE_LOG(err3 == true);
//    ret = HdiSendCommand(codecComp_, OMX_CommandPortEnable, 0, nullptr);
//    FALSE_LOG(ret == HDF_SUCCESS);
    MEDIA_LOG_D("End call HdiSendCommand(OMX_CommandPortEnable inPort)");

    // enable outPort
    auto ret4 = SendCmd(OMX_CommandPortEnable, data1);
    FALSE_LOG(ret4 == Status::OK);
    auto err4 = WaitCmdResult(OMX_CommandPortEnable, data1);
    FALSE_LOG(err4 == true);
//    ret = HdiSendCommand(codecComp_, OMX_CommandPortEnable, data1, nullptr);
//    FALSE_LOG(ret == HDF_SUCCESS);
    MEDIA_LOG_D("End call HdiSendCommand(OMX_CommandPortEnable outPort)");

    // Todo: 这里是否需要重新配置端口？默认先配上
    // reconfigure inPort
    Meta meta;
    meta.Set<Tag::MIME>(adapter_->pluginMime_);
    meta.Set<Tag::VIDEO_WIDTH>(adapter_->width_);
    meta.Set<Tag::VIDEO_HEIGHT>(adapter_->height_);
    meta.Set<Tag::VIDEO_FRAME_RATE>(adapter_->frameRate_);
    meta.Set<Tag::VIDEO_PIXEL_FORMAT>(adapter_->pixelFormat_);
    meta.Set<Tag::MEDIA_BITRATE>(adapter_->bitRate_);
    auto err5 = adapter_->inCodecPort_->Config(meta);
    FALSE_LOG(err5 == Status::OK);
    HdiPortParam portInfo;
    adapter_->inCodecPort_->QueryParam(portInfo);
    adapter_->inBufferCnt_ = portInfo.bufferCount;
    adapter_->inBufferSize_ = portInfo.bufferSize;
    MEDIA_LOG_D("inBufCnt: " PUBLIC_LOG_D32 ", inBufSize: " PUBLIC_LOG_D32 ", width: " PUBLIC_LOG_U32
                        ", height: " PUBLIC_LOG_U32, portInfo.bufferCount, portInfo.bufferSize, portInfo.width, portInfo.height);
    if (!portInfo.enabled) {
        MEDIA_LOG_E("portInfo.enabled = false");
    }

    // reconfigure outPort
//    Meta meta;
    meta.Set<Tag::MIME>(adapter_->pluginMime_);
    meta.Set<Tag::VIDEO_WIDTH>(adapter_->width_);
    meta.Set<Tag::VIDEO_HEIGHT>(adapter_->height_);
    meta.Set<Tag::VIDEO_FRAME_RATE>(adapter_->frameRate_);
    meta.Set<Tag::VIDEO_PIXEL_FORMAT>(adapter_->pixelFormat_);
    meta.Set<Tag::MEDIA_BITRATE>(adapter_->bitRate_);
    auto err6 = adapter_->outCodecPort_->Config(meta);
    FALSE_LOG(err6 == Status::OK);
//    HdiPortParam portInfo;
    adapter_->outCodecPort_->QueryParam(portInfo);
    adapter_->outBufferCnt_ = portInfo.bufferCount;
    adapter_->outBufferSize_ = portInfo.bufferSize;
    MEDIA_LOG_D("outBufCnt: " PUBLIC_LOG_D32 ", outBufSize: " PUBLIC_LOG_D32 ", width: " PUBLIC_LOG_U32
        ", height: " PUBLIC_LOG_U32, portInfo.bufferCount, portInfo.bufferSize, portInfo.width, portInfo.height);
    if (!portInfo.enabled) {
        MEDIA_LOG_E("portInfo.enabled = false");
    }

    // OnEvent second call: 根据端口参数是否改变，决定是否需要重新申请内存，重新分配outBufPool
    MEDIA_LOG_D("Start second call OnEvent");
    event.param = portParam_;
    event.description = "Allocate out buffer pool again";
    callback_->OnEvent(event);
    MEDIA_LOG_D("End second call OnEvent");

    // UseBufferOnPort(PortIndex::PORT_INDEX_INPUT);
    adapter_->inBufPool_.reset();
    adapter_->inBufPool_ = std::make_shared<CodecBufferPool>(codecComp_, adapter_->verInfo_, inPortIndex_, adapter_->inBufferCnt_);
    OHOS::Media::BlockingQueue<std::shared_ptr<Buffer>> inBufQue("TempInBufferQue", adapter_->inBufferCnt_);
    for (uint32_t i = 0; i < adapter_->inBufferCnt_; i++) {
        auto buf = std::make_shared<Buffer>(BufferMetaType::VIDEO);
        if (adapter_->inputMemoryType_ == MemoryType::VIRTUAL_ADDR && !buf->AllocMemory(adapter_->shaAlloc_, adapter_->inBufferSize_)) {
            MEDIA_LOG_E("alloc buffer " PUBLIC_LOG_U32 " fail, i: ", static_cast<uint32_t>(i));
        }
        inBufQue.Push(buf);
    }
    auto inputMemoryType = MemoryType::SHARE_MEMORY;
    if (adapter_->inputMemoryType_ == MemoryType::SURFACE_BUFFER) {
        inputMemoryType = MemoryType::SURFACE_BUFFER;
    }
    bool isInput = true;
    MEDIA_LOG_D("Before UseBuffers, inBufQue_.size: " PUBLIC_LOG_ZU, adapter_->inBufQue_.size());
    adapter_->inBufPool_->UseBuffers(inBufQue, inputMemoryType, isInput, adapter_->inBufferSize_);
    MEDIA_LOG_D("After UseBuffers, inBufPool_.size: " PUBLIC_LOG_U32, adapter_->inBufPool_->EmptyBufferCount());

    // UseBufferOnPort(PortIndex::PORT_INDEX_OUTPUT);
    adapter_->outBufQue_->SetActive(true);
    adapter_->outBufPool_.reset();
    adapter_->outBufPool_ = std::make_shared<CodecBufferPool>(codecComp_, adapter_->verInfo_,
                                                              adapter_->outPortIndex_, adapter_->outBufferCnt_);
    MEDIA_LOG_D("Before UseBuffers, outBufQue_.size: " PUBLIC_LOG_ZU, adapter_->outBufQue_->Size());
    adapter_->outBufPool_->UseBuffers(*(adapter_->outBufQue_), adapter_->outputMemoryType_, false,
                                      adapter_->outBufferSize_);
    MEDIA_LOG_D("After UseBuffers, outBufPool_.size: " PUBLIC_LOG_U32, adapter_->outBufPool_->EmptyBufferCount());

    // FillAllTheBuffer();
    MEDIA_LOG_E("Start call isFirstCall_ = true && FillAllTheOutBuffer()");
    adapter_->isFirstCall_ = true;
    adapter_->FillAllTheOutBuffer();
    MEDIA_LOG_E("End call isFirstCall_ = true && FillAllTheOutBuffer()");

    // push data into hdi decode
    adapter_->HandleFrame();
    MEDIA_LOG_E("adapter_->HandleFrame() end");

    // Todo: 第三次回调按道理来说是不需要的，filter里面处理 QueueOutputBuffer() 的线程，在 outBufferPool 里面没有buffer的时候会阻塞
    // third call: pause QueueOutputBuffer() cancel
    MEDIA_LOG_E("Start third call OnEvent");
    event.description = "Pause thread end";
    callback_->OnEvent(event);
    MEDIA_LOG_E("End third call OnEvent");

    adapter_->isPortSettingChange_ = false;
    MEDIA_LOG_E("End HandleOutPortSetChange.");
}

void CodecCmdExecutor::HandleEventBufferFlag(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_I("HandleEventBufferFlag begin");
    OSAL::ScopedLock lock(mutex_);
    if (data1 == 1 && (data2 & OMX_BUFFERFLAG_EOS)) {
        MEDIA_LOG_D("it is eos, wait buffer eos");
    }
}

void CodecCmdExecutor::HandleEventError(OMX_U32 data1, OMX_U32 data2)
{
    {
        OSAL::ScopedLock lock(mutex_);
        lastCmd_ = -1;
        cond_.NotifyAll();
    }
    // Sometimes, hdi return data1 does not indicate an OMX_ERRORTYPE, call OmxErrorType2String() return OMX_ErrorNone
    auto errorType = OmxErrorType2String(data1);
    MEDIA_LOG_E("HandleEventError begin, error msg: " PUBLIC_LOG_S, errorType.c_str());
    if (errorType == "OMX_ErrorNone" && static_cast<OMX_INDEXTYPE>(data2) == OMX_IndexParamPortDefinition) {
        if (data1 == inPortIndex_) {
            MEDIA_LOG_E("Unknown error on input port");
        } else {
            MEDIA_LOG_E("Input data does not contain keyframes, unable to obtain output data.");
        }
    }
}
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif