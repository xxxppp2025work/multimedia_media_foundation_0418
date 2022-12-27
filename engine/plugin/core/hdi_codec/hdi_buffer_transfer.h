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
#ifndef HISTREAMER_HDIBUFFERHANDLER_H
#define HISTREAMER_HDIBUFFERHANDLER_H

#include <map>
#include <list>
#include <unordered_map>
#include "foundation/osal/thread/condition_variable.h"
#include "hdi_common.h"
#include "foundation/log.h"
#include "foundation/osal/thread/mutex.h"
#include "foundation/osal/thread/scoped_lock.h"
#include "common/plugin_types.h"
#include "hdf_base.h"
#include "hdi_utils.h"
#include "osal/utils/util.h"
#include "osal/thread/task.h"

namespace OHOS {
namespace Media {
namespace Plugin {
#define RETURN_IF_STOP(state) \
do { \
    if ((state) == BufferTransferState::STOPPED) { \
        MEDIA_LOG_I("transfer has stopped"); \
        return Status::OK; \
    } \
} while (0)

class HdiBufferTransfer {
public:
    virtual ~HdiBufferTransfer();
    Status Init(CodecComponentType* handle, PortIndex portIndex, CompVerInfo& verInfo);
    Status Start();
    Status Stop();
    Status ChangePortState(bool isActive, bool enable);
    Status WaitPortState(PortState targetState);
    Status InitOmxBuffers();
    Status FreeOmxBuffers();
    Status Flush(bool enable);
    Status WaitFlushed();
    Status ReceiveBuffer(const BufferPtr& bufferPtr);
    Status ReceiveOmxBuffer(uint32_t bufferId);
    Status GetBufferParam(BufferAttribute attribute, ValueType& value);
    Status InitBufferMeta();
    Status FreeBuffers();
protected:
    virtual Status InitOmxBufferQueue() = 0;
    virtual Status DoTransfer(BufferPtr& bufferPtr, OmxBufferPtr& omxBufferPtr) = 0;
    Status TransferBufferNoLocked();
    std::string name_;
    CodecComponentType* codecComp_;
    CompVerInfo verInfo_;
    bool isFlush_ {false};
    PortIndex portIndex_;
    PortState portState_;
    OSAL::Mutex mutex_;
    OSAL::ConditionVariable cond_;
    OSAL::ConditionVariable emptyCond_;
    OSAL::ConditionVariable fullCond_;
    OSAL::ConditionVariable omxEmptyCond_;
    OSAL::ConditionVariable omxFullCond_;
    std::list<BufferPtr> bufferQueue_;
    std::list<OmxBufferPtr> omxBufferQueue_;
    int32_t queueCapacity_;
    int32_t omxQueueCapacity_;
    uint32_t bufferCnt_;
    uint32_t bufferSize_;
    BufferTransferState state_ {BufferTransferState::IDLE};
    std::unordered_map<uint32_t, BufferInfoPtr> bufferIdMap_;
};
}
}
}
#endif // HISTREAMER_HDIBUFFERHANDLER_H
#endif