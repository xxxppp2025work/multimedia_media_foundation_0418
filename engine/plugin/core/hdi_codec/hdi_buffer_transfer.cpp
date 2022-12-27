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
#include "hdi_buffer_transfer.h"
#include "OMX_Component.h"

namespace OHOS {
namespace Media {
namespace Plugin {
Status HdiBufferTransfer::Init(CodecComponentType* codecComp, PortIndex portIndex, CompVerInfo& verInfo)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " hdi buffer transfer init begin", name_.c_str());
    codecComp_ = codecComp;
    portIndex_ = portIndex;
    verInfo_ = verInfo;
    InitBufferMeta();
    if (portState_ == PortState::DEACTIVATED) {
        ChangePortState(true, true);
    }
    MEDIA_LOG_D(PUBLIC_LOG_S " hdi buffer transfer init end", name_.c_str());
    return Status::OK;
}

HdiBufferTransfer::~HdiBufferTransfer()
{
    MEDIA_LOG_D("hdi buffer transfer deinit");
    Stop();
}

Status HdiBufferTransfer::Start()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " hdi buffer transfer start begin", name_.c_str());
    state_ = BufferTransferState::START;
    TransferBufferNoLocked();
    cond_.NotifyAll();
    return Status::OK;
}

Status HdiBufferTransfer::Stop()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " hdi buffer transfer stop begin", name_.c_str());
    RETURN_IF_STOP(state_);
    state_ = BufferTransferState::STOPPED;
    bufferQueue_.clear();
    cond_.NotifyAll();
    emptyCond_.NotifyAll();
    fullCond_.NotifyAll();
    omxEmptyCond_.NotifyAll();
    omxFullCond_.NotifyAll();
    MEDIA_LOG_D("stop end");
    return Status::OK;
}

Status HdiBufferTransfer::InitBufferMeta()
{
    MEDIA_LOG_D(PUBLIC_LOG_S " InitBufferMeta begin", name_.c_str());
    OMX_PARAM_PORTDEFINITIONTYPE param;
    InitOmxParam(param, verInfo_);
    param.nPortIndex = (OMX_U32)portIndex_;
    auto ret = codecComp_->GetParameter(codecComp_, OMX_IndexParamPortDefinition, (int8_t *)&param, sizeof(param));
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret), "get parameter ret: " PUBLIC_LOG_S,
                  HdfStatus2String(ret).c_str());
    bufferSize_ = param.nBufferSize;
    bufferCnt_ = param.nBufferCountActual;
    portState_ = param.bEnabled ? PortState::ACTIVATED : PortState::DEACTIVATED;
    MEDIA_LOG_D("PortIndex: " PUBLIC_LOG_S ", bufCnt: " PUBLIC_LOG_D32 ", bufSize: " PUBLIC_LOG_D32 " portState: "
    PUBLIC_LOG_D32, PortIndex2String(portIndex_).c_str(), bufferCnt_, bufferSize_, portState_);
    return Status::OK;
}

Status HdiBufferTransfer::ChangePortState(bool isActive, bool enable)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " change port state begin, portState: " PUBLIC_LOG_U32 " active: " PUBLIC_LOG_U32
                        " enable:" PUBLIC_LOG_U32, name_.c_str(), portState_, isActive, enable);
    if (enable) {
        OMX_COMMANDTYPE cmdType = isActive ? OMX_CommandPortEnable : OMX_CommandPortDisable;
        portState_ = isActive ? PortState::ACTIVATING : PortState::DEACTIVATING;
        auto ret = codecComp_->SendCommand(codecComp_, cmdType, (uint32_t)portIndex_, nullptr, 0);
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret),
            "change port State ret: " PUBLIC_LOG_S, HdfStatus2String(ret).c_str());
        state_ = BufferTransferState::WAIT;
    } else {
        portState_ = isActive ? PortState::ACTIVATED : PortState::DEACTIVATED;
        cond_.NotifyAll();
    }
    MEDIA_LOG_D("change port state end");
    return Status::OK;
}

Status HdiBufferTransfer::WaitPortState(PortState targetState)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " wait for port state begin, currentState: " PUBLIC_LOG_D32
        " targetState: " PUBLIC_LOG_D32, name_.c_str(), portState_, targetState);
    cond_.Wait(lock,
        [this, targetState] { return portState_ == targetState || state_ == BufferTransferState::STOPPED;});
    MEDIA_LOG_D("wait for port state end");
    return Status::OK;
}

Status HdiBufferTransfer::InitOmxBuffers()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " init omx buffers begin", name_.c_str());
    FALSE_RETURN_V_MSG(state_ == BufferTransferState::WAIT || state_ == BufferTransferState::IDLE,
        Status::ERROR_WRONG_STATE, "cannot init buffers");
    InitOmxBufferQueue();
    MEDIA_LOG_D(PUBLIC_LOG_S " init omx buffers end", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::FreeOmxBuffers()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " free omx buffers begin omxQueueSize:" PUBLIC_LOG_D32
        ", omxQueueCap:" PUBLIC_LOG_D32 ", state:" PUBLIC_LOG_D32,
        name_.c_str(), omxBufferQueue_.size(), omxQueueCapacity_, state_);
    cond_.Wait(lock,
        [this] { return omxBufferQueue_.size() == omxQueueCapacity_ || state_ == BufferTransferState::STOPPED;});
    RETURN_IF_STOP(state_);
    for (auto it = omxBufferQueue_.begin(); it != omxBufferQueue_.end();) {
        auto ret = codecComp_->FreeBuffer(codecComp_, static_cast<uint32_t>(portIndex_), it->get());
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret), "free buffer ret: " PUBLIC_LOG_S,
                           HdfStatus2String(ret).c_str());
        it = omxBufferQueue_.erase(it);
    }
    MEDIA_LOG_D(PUBLIC_LOG_S " free omx buffers success", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::Flush(bool enable)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " flush begin, isStart: " PUBLIC_LOG_D32, name_.c_str(), enable);
    cond_.Wait(lock, [this] {return state_ == BufferTransferState::START || state_ == BufferTransferState::STOPPED;});
    RETURN_IF_STOP(state_);
    if (enable) {
        isFlush_ = true;
        bufferQueue_.clear();
        fullCond_.NotifyAll();
        auto ret = codecComp_->SendCommand(codecComp_, OMX_CommandFlush, static_cast<uint32_t>(portIndex_), nullptr, 0);
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret), "Flush failed, ret: " PUBLIC_LOG_S,
                             HdfStatus2String(ret).c_str());
    } else {
        isFlush_ = false;
        cond_.NotifyAll();
    }
    MEDIA_LOG_D(PUBLIC_LOG_S " flush end", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::WaitFlushed()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D(PUBLIC_LOG_S " wait flushed begin", name_.c_str());
    cond_.Wait(lock,
        [this] {return !isFlush_ || state_ == BufferTransferState::STOPPED;});
    MEDIA_LOG_D(PUBLIC_LOG_S  " wait flushed end", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::ReceiveBuffer(const BufferPtr& bufferPtr)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_DD(PUBLIC_LOG_S " receive buffer begin", name_.c_str());
    RETURN_IF_STOP(state_);
    if (queueCapacity_ == bufferQueue_.size()) {
        fullCond_.Wait(lock);
        RETURN_IF_STOP(state_);
    }
    bufferQueue_.push_back(bufferPtr);
    emptyCond_.NotifyAll();
    if (state_ ==  BufferTransferState::WAIT && bufferQueue_.size() == queueCapacity_) {
        MEDIA_LOG_D("notify all back");
        cond_.NotifyAll();
    }
    TransferBufferNoLocked();
    MEDIA_LOG_DD(PUBLIC_LOG_S "receive buffer end", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::ReceiveOmxBuffer(uint32_t bufferId)
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_DD(PUBLIC_LOG_S " receive omxBuffer begin:" PUBLIC_LOG_U32, name_.c_str(), bufferId);
    RETURN_IF_STOP(state_);
    if (omxBufferQueue_.size() == omxQueueCapacity_) {
        omxFullCond_.Wait(lock);
        RETURN_IF_STOP(state_);
    }
    auto it = bufferIdMap_.find(bufferId);
    FALSE_RETURN_V_MSG(it != bufferIdMap_.end(), Status::ERROR_INVALID_PARAMETER, "bufferId not exists");
    omxBufferQueue_.push_back(it->second->omxBufferPtr_);
    omxEmptyCond_.NotifyAll();
    if (state_ ==  BufferTransferState::WAIT && omxBufferQueue_.size() == omxQueueCapacity_) {
        MEDIA_LOG_D("notify all back");
        cond_.NotifyAll();
    }
    TransferBufferNoLocked();
    MEDIA_LOG_DD(PUBLIC_LOG_S "receive omxBuffer begin", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::TransferBufferNoLocked()
{
    MEDIA_LOG_DD(PUBLIC_LOG_S " transfer buffer begin", name_.c_str());
    if (state_ != BufferTransferState::START) {
        return Status::OK;
    }
    bool notifyFull = false;
    while (!omxBufferQueue_.empty() && !bufferQueue_.empty()) {
        auto omxBuffer = omxBufferQueue_.front();
        omxBufferQueue_.pop_front();
        auto bufferPtr = bufferQueue_.front();
        bufferQueue_.pop_front();
        notifyFull = true;
        DoTransfer(bufferPtr, omxBuffer);
    }
    if (notifyFull) {
        fullCond_.NotifyAll();
        omxFullCond_.NotifyAll();
    }
    MEDIA_LOG_DD(PUBLIC_LOG_S " transfer buffer end", name_.c_str());
    return Status::OK;
}

Status HdiBufferTransfer::GetBufferParam(BufferAttribute attribute, ValueType& value)
{
    MEDIA_LOG_D("GetParameter begin");
    switch (attribute) {
        case BufferAttribute::BUFFER_COUNT:
            value = bufferCnt_;
            break;
        case BufferAttribute::BUFFER_SIZE:
            value = bufferSize_;
            break;
        default:
            MEDIA_LOG_W("ignore this attribute: " PUBLIC_LOG_D32, attribute);
            break;
    }
    return Status::OK;
}

Status HdiBufferTransfer::FreeBuffers()
{
    OSAL::ScopedLock lock(mutex_);
    MEDIA_LOG_D("FreeBuffers begin");
    cond_.Wait(lock, [this] { return bufferQueue_.size() == queueCapacity_ || state_ == BufferTransferState::STOPPED;});
    RETURN_IF_STOP(state_);
    bufferQueue_.clear();
    return Status::OK;
}
}
}
}
#endif