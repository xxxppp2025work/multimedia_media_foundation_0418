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
#include "hdi_in_buffer_transfer.h"
#include "codec_component_manager.h"
#include "codec_omx_ext.h"

namespace OHOS {
namespace Media {
namespace Plugin {
HdiInBufferTransfer::HdiInBufferTransfer()
{
    MEDIA_LOG_D("HdiInBufferTransfer ctor");
    name_ = "inBufferTransfer";
    queueCapacity_ = HDI_QUEUE_NO_LIMIT;
    omxQueueCapacity_ = DEFAULT_IN_BUFFER_OMX_QUEUE_SIZE;
    allocator_ = std::make_shared<ShareAllocator>(Plugin::ShareMemType::READ_WRITE_TYPE);
}

Status HdiInBufferTransfer::InitOmxBufferQueue()
{
    bufferIdMap_.clear();
    omxBufferQueue_.clear();
    for (uint32_t num = 0; num < bufferCnt_; num++) {
        auto omxBufferPtr = std::make_shared<OmxCodecBuffer>();
        std::shared_ptr<ShareMemory> sharedMemPtr = std::make_shared<ShareMemory>(bufferSize_, allocator_, 0);
        omxBufferPtr->size = sizeof(OmxCodecBuffer);
        omxBufferPtr->version.s.nVersionMajor = verInfo_.compVersion.s.nVersionMajor;
        omxBufferPtr->allocLen = bufferSize_;
        omxBufferPtr->fenceFd = -1; // check use -1 first with no window
        omxBufferPtr->pts = 0;
        omxBufferPtr->flag = 0;
        omxBufferPtr->bufferType = CODEC_BUFFER_TYPE_AVSHARE_MEM_FD;
        omxBufferPtr->bufferLen = sizeof(int);
        omxBufferPtr->type = READ_ONLY_TYPE;
        omxBufferPtr->buffer = (uint8_t *)(int64_t)sharedMemPtr->GetShareMemoryFd();
        omxBufferQueue_.emplace_back(omxBufferPtr);
        auto ret = codecComp_->UseBuffer(codecComp_, (uint32_t)portIndex_, omxBufferPtr.get());
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret), "use buffer ret: " PUBLIC_LOG_S,
                           HdfStatus2String(ret).c_str());
        auto bufferInfoPtr = std::make_shared<BufferInfo>();
        bufferInfoPtr->omxBufferPtr_ = omxBufferPtr;
        bufferInfoPtr->shareMemPtr = sharedMemPtr;
        bufferIdMap_.emplace(omxBufferPtr->bufferId, bufferInfoPtr);
        MEDIA_LOG_D("alloc share memory done");
    }
    return Status::OK;
}

Status HdiInBufferTransfer::DoTransfer(BufferPtr& bufferPtr, OmxBufferPtr& omxBufferPtr)
{
    MEDIA_LOG_D("InBufferTransfer transfer bufferId:" PUBLIC_LOG_U32, omxBufferPtr->bufferId);
    auto iter = bufferIdMap_.find(omxBufferPtr->bufferId);
    auto bufferInfo = iter->second;
    FALSE_RETURN_V_MSG(iter != bufferIdMap_.end(), Status::ERROR_INVALID_DATA,
                       "bufferId:" PUBLIC_LOG_U32 " unbind", omxBufferPtr->bufferId);
    omxBufferPtr->flag = Translate2omxFlagSet(bufferPtr->flag);
    omxBufferPtr->pts = bufferPtr->pts;
    MEDIA_LOG_D("plugin flag: " PUBLIC_LOG_U32 ", pts: " PUBLIC_LOG_D64 ", bufferId:" PUBLIC_LOG_U32,
        omxBufferPtr->flag, omxBufferPtr->pts, omxBufferPtr->bufferId);
    if (bufferPtr->flag & BUFFER_FLAG_EOS) {
        MEDIA_LOG_D("EOS flag receive");
    } else {
        auto mem = bufferPtr->GetMemory();
        if (mem == nullptr) {
            MEDIA_LOG_D("bufferPtr->GetMemory() return nullptr");
            return Status::ERROR_INVALID_DATA;
        }
        const uint8_t* memAddr = mem->GetReadOnlyData();
        if (memAddr == nullptr) {
            MEDIA_LOG_D("mem->GetReadOnlyData() return nullptr");
            return Status::ERROR_INVALID_DATA;
        }
        size_t bufLen = mem->GetSize();
        bufferInfo->shareMemPtr->Write(memAddr, bufLen, 0);
        omxBufferPtr->offset = 0;
        omxBufferPtr->filledLen = bufLen;
    }
    MEDIA_LOG_D("FillInOmxBuffer end, bufferId: " PUBLIC_LOG_U32, omxBufferPtr->bufferId);
    int32_t ret = codecComp_->EmptyThisBuffer(codecComp_, omxBufferPtr.get());
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION,
        "transfer buffer failed, bufferId:" PUBLIC_LOG_D32, omxBufferPtr->bufferId);
    return Status::OK;
}
}
}
}
#endif