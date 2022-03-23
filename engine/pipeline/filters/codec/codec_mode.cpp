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

#include "codec_mode.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
ErrorCode CodecMode::Init(std::shared_ptr<Plugin::Codec>& plugin,
                          std::vector<POutPort>& outPorts,
                          std::shared_ptr<BufferPool<AVBuffer>>& outBufPool)
{
    if (plugin == nullptr) {
        return ErrorCode::ERROR_INVALID_PARAMETER_VALUE;
    }
    plugin_ = plugin;
    outPorts_ = outPorts;
    outBufPool_ = outBufPool;
    Prepare();
}

ErrorCode CodecMode::Prepare()
{
    return ErrorCode::SUCCESS;
}

void CodecMode::SetInBufferPoolSize(uint32_t inBufPoolSize)
{
    inBufPoolSize_ = inBufPoolSize;
}

void CodecMode::SetOutBufferPoolSize(uint32_t outBufPoolSize)
{
    outBufPoolSize_ = outBufPoolSize;
}

uint32_t CodecMode::GetInBufferPoolSize()
{
    return inBufPoolSize_;
}

uint32_t CodecMode::GetOutBufferPoolSize()
{
    return outBufPoolSize_;
}

} // namespace Pipeline
} // namespace Media
} // namespace OHOS