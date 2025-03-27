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

#ifndef MEDIA_XCOLLIE_H
#define MEDIA_XCOLLIE_H

#include <string>
#include <map>
#include <mutex>

namespace OHOS {
namespace Media {
using XcollieCallback = std::function<void (void *)>;

class __attribute__((visibility("default"))) MediaXCollie {
public:
    static MediaXCollie &GetInstance();
    std::vector<int32_t> SetTimer(const std::string &name, bool recovery = false, uint32_t timeout = 10); // 10s
    std::vector<int32_t> SetTimerTask(
        const std::string &name, uint32_t freezeTimeout, XcollieCallback freezeCallback, bool recovery);
    std::vector<int32_t> SetTimerByLog(const std::string &name, uint32_t timeout = 10); // 10s
    void CancelTimer(int32_t id);
    int32_t Dump(int32_t fd);
    constexpr static uint32_t timerTimeout = 10;
private:
    MediaXCollie() = default;
    ~MediaXCollie();
    void TimerCallback(void *data);

    std::mutex mutex_;
    std::map<int32_t, std::string> dfxDumper_;
    uint32_t threadDeadlockCount_ = 0;
};

class __attribute__((visibility("hidden"))) MediaXcollieTimer {
public:
    MediaXcollieTimer(const std::string &name, bool recovery = false, uint32_t timeout = 10)
    {
        ids_ = MediaXCollie::GetInstance().SetTimer(name, recovery, timeout);
    };

// 1、name  2、warnTimeout告警阈值  3、freezeTimeout 超过说明卡死 4、warnCallback freezeCallback
    MediaXcollieTimer(const std::string &name,
        uint32_t freezeTimeout = 0, XcollieCallback freezeCallback = nullptr, bool recovery = false)
    {
        ids_ = MediaXCollie::GetInstance().SetTimerTask(name, freezeTimeout, freezeCallback, recovery);
    };

    MediaXcollieTimer(const std::string &name, uint32_t timeout)
    {
        ids_ = MediaXCollie::GetInstance().SetTimerByLog(name, timeout);
    }

    ~MediaXcollieTimer()
    {
        for (auto id : ids_) {
            MediaXCollie::GetInstance().CancelTimer(id);
        }
    }
private:
    std::vector<int32_t> ids_;
};

#define LISTENER(statement, args...) { OHOS::Media::MediaXcollieTimer xCollie(args); statement; }
#define LISTENERFREEZE(statement, args...) { OHOS::Media::MediaXcollieTimer xCollie(args); statement; }
} // namespace Media
} // namespace OHOS
#endif // MEDIA_XCOLLIE_H