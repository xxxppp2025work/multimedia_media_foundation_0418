/*
 * Copyright (c) 2021-2024 Huawei Device Co., Ltd.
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

#include <ctime>
#include "media_log.h"
#include "monitor_utils.h"

namespace OHOS {
namespace MediaMonitor {

static constexpr int ONE_BILLION = 1000000000;

uint64_t TimeUtils::GetCurSec()
{
    uint64_t result = -1; // -1 for bad result.
    struct timespec time;
    clockid_t clockId = CLOCK_MONOTONIC;
    int ret = clock_gettime(clockId, &time);
    CHECK_AND_RETURN_RET_LOG(ret >= 0, result, "GetCurSec fail, result:%{public}d", ret);

    result = static_cast<uint64_t>((time.tv_sec) + (time.tv_nsec/ONE_BILLION));
    MEDIA_INFO_LOG("TimeUtils GetCurSec result %{public}llu", result);
    return result;
}

} // namespace MediaMonitor
} // namespace OHOS