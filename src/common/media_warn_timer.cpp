/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#include "media_warn_timer.h"
#include <unistd.h>
#include "media_core.h"
#include "log.h"

namespace {
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = {LOG_CORE, LOG_DOMAIN_PLAYER, "MediaWarn"};
}

namespace OHOS {
namespace Media {

MediaWarn& MediaWarn::GetInstance()
{
    static MediaWarn instance;
    return instance;
}

MediaWarn::~MediaWarn()
{
    MEDIA_LOG_I("~MediaWarnTimer()");
    std::lock_guard<std::mutex> lock(mutex_);
#ifdef MEDIA_WARN_ENABLE
    for (const auto &iter : dfxDumper_) {
        MediaWarn::GetInstance().CancelWarnTimer(iter.first);
    }
#endif
    dfxDumper_.clear();
}

void MediaWarn::TimerCallback(void *data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    threadDeadlockCount_++;
    MEDIA_LOG_E("media threadDeadlockCount: %{public}d", threadDeadlockCount_);
    static constexpr uint32_t threshold = 5; // >5 Restart service
    if (threadDeadlockCount_ >= threshold) {
        _exit(-1);
    }
}

// 设置 warn 超时任务
std::vector<int32_t> MediaWarn::SetWarnTimer(const std::string& name, uint32_t warnTimeout, WarnCallback warnCallback)
{
    MEDIA_LOG_I("MediaWarn::SetWarnTimer in");
    std::vector<int32_t> ids;
#ifdef MEDIA_WARN_ENABLE
    MEDIA_LOG_I("warnTimeout = %{public}d", warnTimeout);
    int32_t warnId = timeoutChecker.addTask(warnTimeout, warnCallback, this);
    if (warnId != -1) {
        MEDIA_LOG_I("warnId is valid");
        std::lock_guard<std::mutex> lock(mutex_);
        dfxDumper_.emplace(warnId, name);
    }
    ids.emplace_back(warnId);
#else
    ids.emplace_back(-1);
#endif
    return ids;
}

// 取消 warn 任务
void MediaWarn::CancelWarnTimer(int32_t id)
{
    timeoutChecker.removeTask(id);
}

} // namespace Media
} // namespace OHOS
