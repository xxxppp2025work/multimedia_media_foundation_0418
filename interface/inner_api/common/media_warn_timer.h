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

#ifndef MEDIA_WARN_TIMER_H
#define MEDIA_WARN_TIMER_H

#include <string>
#include <map>
#include <mutex>
#include "timeout_checker.h"

namespace OHOS {
namespace Media {

using WarnCallback = std::function<void(void*)>;

class __attribute__((visibility("default"))) MediaWarn {
public:
    static MediaWarn &GetInstance();
    std::vector<int32_t> SetWarnTimer(const std::string& name, uint32_t warnTimeout, WarnCallback warnCallback);
    void CancelWarnTimer(int32_t id);

private:
    MediaWarn() = default;
    ~MediaWarn();
    void TimerCallback(void *data);

    std::mutex mutex_;
    std::map<int32_t, std::string> dfxDumper_;
    uint32_t threadDeadlockCount_ = 0;
    TimeoutChecker timeoutChecker;
};

class __attribute__((visibility("hidden"))) MediaWarnTimer {
public:
    MediaWarnTimer(const std::string& name, uint32_t warnTimeout, WarnCallback warnCallback)
    {
        ids_ = MediaWarn::GetInstance().SetWarnTimer(name, warnTimeout, warnCallback);
    }

    ~MediaWarnTimer()
    {
        for (auto id : ids_) {
            MediaWarn::GetInstance().CancelWarnTimer(id);
        }
    }

private:
    std::vector<int32_t> ids_;
};

#define LISTENERWARN(statement, args...) { OHOS::Media::MediaWarnTimer warnTimer(args); statement; }
} // namespace Media
} // namespace OHOS

#endif // MEDIA_WARN_TIMER_H
