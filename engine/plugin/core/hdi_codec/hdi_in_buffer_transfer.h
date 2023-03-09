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
#ifndef HISTREAMER_HDI_IN_BUFFER_TRANSFER_H
#define HISTREAMER_HDI_IN_BUFFER_TRANSFER_H

#include "hdi_buffer_transfer.h"
#include <list>
#include "common/share_memory.h"

namespace OHOS {
namespace Media {
namespace Plugin {
class HdiInBufferTransfer : public HdiBufferTransfer {
public:
    HdiInBufferTransfer();
protected:
    Status InitOmxBufferQueue() override;
    Status DoTransfer(BufferPtr& bufferPtr, OmxBufferPtr& omxBufferPtr) override;
private:
    std::shared_ptr<ShareAllocator> allocator_;
};
}
}
}
#endif // HISTREAMER_HDI_IN_BUFFER_TRANSFER_H
#endif