/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#ifndef HIAPPEVENT_AGENT_H
#define HIAPPEVENT_AGENT_H

#include <string>
#include <mutex>
#include "hitrace/tracechain.h"

namespace OHOS {
namespace Media {

class HiAppEventAgent {
public:
    void Begin();
    void WriteEndEvent(
        const std::string& transId, const int errCode, const std::string& message, HiviewDFX::HiTraceId traceId = HiviewDFX::HiTraceId());
    std::string GenerateSecureTransId();

private:
    int64_t AddProcessor();
    int64_t processorId_ = -1;
    std::mutex mutex_;     
};

} // namespace Media
} // namespace OHOS

#endif // HIAPPEVENT_AGENT_H
