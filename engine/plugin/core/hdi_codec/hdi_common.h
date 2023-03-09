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
#ifndef HISTREAMER_HDI_COMMON_H
#define HISTREAMER_HDI_COMMON_H
#include <memory>
#include "OMX_Types.h"
#include "common/plugin_buffer.h"
#include "common/share_memory.h"
#include "codec_component_type.h"

namespace OHOS {
namespace Media {
namespace Plugin {
    constexpr int32_t DEFAULT_IN_BUFFER_OMX_QUEUE_SIZE = 4;
    constexpr int32_t DEFAULT_OUT_BUFFER_OMX_QUEUE_SIZE = 21;
    constexpr int32_t DEFAULT_OUT_BUFFER_QUEUE_SIZE = 21;
    constexpr int32_t HDI_QUEUE_NO_LIMIT = -1;

    using BufferPtr = std::shared_ptr<Buffer>;
    using OmxBufferPtr = std::shared_ptr<OmxCodecBuffer>;
    using ShareMemPtr = std::shared_ptr<ShareMemory>;
    enum class PortIndex { PORT_INDEX_INPUT = 0, PORT_INDEX_OUTPUT = 1 };
    enum class PortState {
        DEACTIVATED,
        ACTIVATED,
        DEACTIVATING,
        ACTIVATING
    };

    enum class BufferTransferState {
        STOPPED = -1,
        IDLE,
        WAIT,
        START
    };

    enum BufferAttribute {
        BUFFER_COUNT,
        BUFFER_SIZE,
    };

    struct BufferInfo {
        OmxBufferPtr omxBufferPtr_;
        BufferPtr bufferPtr_;
        ShareMemPtr shareMemPtr;
    };
    using BufferInfoPtr = std::shared_ptr<BufferInfo>;
}
}
}
#endif // HISTREAMER_HDI_COMMON_H
#endif