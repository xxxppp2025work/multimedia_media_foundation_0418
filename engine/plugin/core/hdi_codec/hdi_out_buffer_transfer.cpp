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
#include "hdi_out_buffer_transfer.h"
#include "codec_component_manager.h"
#include "codec_omx_ext.h"
#include "common/surface_memory.h"

namespace OHOS {
namespace Media {
namespace Plugin {
HdiOutBufferTransfer::HdiOutBufferTransfer()
{
    MEDIA_LOG_D("HdiOutBufferTransfer ctor");
    name_ = "outBufferTransfer";
    queueCapacity_ = DEFAULT_OUT_BUFFER_QUEUE_SIZE;
    omxQueueCapacity_ = DEFAULT_OUT_BUFFER_OMX_QUEUE_SIZE;
}

Status HdiOutBufferTransfer::InitOmxBufferQueue()
{
    MEDIA_LOG_D("init out buffer queue");
    bufferIdMap_.clear();
    omxBufferQueue_.clear();
    for (auto& bufferPtr : bufferQueue_) {
        auto omxBufferPtr = std::make_shared<OmxCodecBuffer>();
        omxBufferPtr->size = sizeof(OmxCodecBuffer);
        omxBufferPtr->version.s.nVersionMajor = verInfo_.compVersion.s.nVersionMajor;
        omxBufferPtr->allocLen = bufferSize_;
        omxBufferPtr->fenceFd = -1; // check use -1 first with no window
        omxBufferPtr->pts = 0;
        omxBufferPtr->flag = 0;
        omxBufferPtr->bufferType = CODEC_BUFFER_TYPE_HANDLE;
        BufferHandle* bufferHandle = std::static_pointer_cast<Plugin::SurfaceMemory>(bufferPtr->GetMemory())->
                GetSurfaceBuffer()->GetBufferHandle();
        FALSE_RETURN_V_MSG(bufferHandle, Status::ERROR_INVALID_PARAMETER, "bufferHandle is null");
        omxBufferPtr->bufferLen =
                sizeof(BufferHandle) + (sizeof(int32_t) * (bufferHandle->reserveFds + bufferHandle->reserveInts));
        omxBufferPtr->buffer = (uint8_t*)bufferHandle;
        auto ret = codecComp_->UseBuffer(codecComp_, (uint32_t)portIndex_, omxBufferPtr.get());
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret), "use buffer ret: " PUBLIC_LOG_S,
                           HdfStatus2String(ret).c_str());
        MEDIA_LOG_D("useBuffer success bufferId:" PUBLIC_LOG_D32, omxBufferPtr->bufferId);
        omxBufferQueue_.emplace_back(omxBufferPtr);
        auto bufferInfoPtr = std::make_shared<BufferInfo>();
        bufferInfoPtr->omxBufferPtr_ = omxBufferPtr;
        bufferInfoPtr->bufferPtr_ = bufferPtr;
        bufferIdMap_.emplace(omxBufferPtr->bufferId, bufferInfoPtr);
    }
    return Status::OK;
}

Status HdiOutBufferTransfer::DoTransfer(BufferPtr& bufferPtr, OmxBufferPtr& omxBufferPtr)
{
    MEDIA_LOG_D("OutBufferTransfer transfer bufferId:" PUBLIC_LOG_U32, omxBufferPtr->bufferId);
    auto it = bufferIdMap_.find(omxBufferPtr->bufferId);
    FALSE_RETURN_V_MSG(it != bufferIdMap_.end(), Status::ERROR_INVALID_PARAMETER,
        "bufferId " PUBLIC_LOG_U32 " not exists", omxBufferPtr->bufferId);
    it->second->bufferPtr_ = bufferPtr;
    omxBufferPtr->pts = 0;
    omxBufferPtr->flag = 0;
    auto outMem = std::static_pointer_cast<Plugin::SurfaceMemory>(bufferPtr->GetMemory());
    FALSE_RETURN_V(outMem != nullptr, Status::ERROR_INVALID_PARAMETER);
    auto surfaceBuf = outMem->GetSurfaceBuffer();
    FALSE_RETURN_V(surfaceBuf != nullptr, Status::ERROR_INVALID_PARAMETER);

    BufferHandle* bufferHandle = surfaceBuf->GetBufferHandle();
    omxBufferPtr->bufferLen = sizeof(BufferHandle) +
                              sizeof(int32_t) * (bufferHandle->reserveFds + bufferHandle->reserveInts);
    omxBufferPtr->buffer = (uint8_t*)bufferHandle;
    int32_t ret = codecComp_->FillThisBuffer(codecComp_, omxBufferPtr.get());
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION,
        "TransOutputBufToOmx failed, bufferId:" PUBLIC_LOG_D32, omxBufferPtr->bufferId);
    MEDIA_LOG_D("TransOutputBufToOmx end, omxBufferId: " PUBLIC_LOG_U32, omxBufferPtr->bufferId);
    return Status::OK;
}

Status HdiOutBufferTransfer::ReleaseBufferReference(uint32_t bufferId, BufferPtr& bufferPtr)
{
    auto it = bufferIdMap_.find(bufferId);
    FALSE_RETURN_V_MSG(it != bufferIdMap_.end(), Status::ERROR_INVALID_PARAMETER,
        "bufferId " PUBLIC_LOG_U32 " not exists", bufferId);
    bufferPtr = std::move(it->second->bufferPtr_);
    return Status::OK;
}
}
}
}
#endif