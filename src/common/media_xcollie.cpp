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

#include "media_xcollie.h"
#include <unistd.h>
#include "media_core.h"
#include "log.h"
#ifdef MEDIA_HICOLLIE_ENABLE
#include "xcollie/xcollie.h"
#include "xcollie/xcollie_define.h"
#endif

namespace {
constexpr OHOS::HiviewDFX::HiLogLabel LABEL = {LOG_CORE, LOG_DOMAIN_PLAYER, "MediaXCollie"};
}

namespace OHOS {
namespace Media {
// static constexpr const uint32_t DEFAULT_ZERO = 0;

MediaXCollie &MediaXCollie::GetInstance()
{
    static MediaXCollie instance;
    return instance;
}

MediaXCollie::~MediaXCollie()
{
    MEDIA_LOG_I("~MediaXCollie()");
    std::lock_guard<std::mutex> lock(mutex_);
#ifdef MEDIA_HICOLLIE_ENABLE
    for (const auto &iter : dfxDumper_) {
        HiviewDFX::XCollie::GetInstance().CancelTimer(iter.first);
    }
#endif
    dfxDumper_.clear();
}

void MediaXCollie::TimerCallback(void *data)
{
    std::lock_guard<std::mutex> lock(mutex_);
    threadDeadlockCount_++;
    MEDIA_LOG_E("media threadDeadlockCount: %{public}d", threadDeadlockCount_);
    static constexpr uint32_t threshold = 5; // >5 Restart service
    if (threadDeadlockCount_ >= threshold) {
        _exit(-1);
    }
}

int32_t MediaXCollie::Dump(int32_t fd)
{
    std::lock_guard<std::mutex> lock(mutex_);
    std::string dumpString = "------------------MediaXCollieDfx------------------\n";
    for (const auto &iter : dfxDumper_) {
        dumpString += "WaitTask-----";
        dumpString += iter.second;
        dumpString += "-----\n";
    }
    if (fd != -1) {
        write(fd, dumpString.c_str(), dumpString.size());
        dumpString.clear();
    }
    return MSERR_OK;
}

std::vector<int32_t> MediaXCollie::SetTimer(const std::string &name, bool recovery, uint32_t timeout)
{
    std::vector<int32_t> ids;
#ifdef MEDIA_HICOLLIE_ENABLE
    auto func = [this](void *data) {
        this->TimerCallback(data);
    };

    unsigned int flag = HiviewDFX::XCOLLIE_FLAG_LOG | HiviewDFX::XCOLLIE_FLAG_NOOP;
    if (recovery) {
        flag |= HiviewDFX::XCOLLIE_FLAG_RECOVERY;
    }
    int32_t id = HiviewDFX::XCollie::GetInstance().SetTimer(name, timeout, func, this, flag);
    if (id != HiviewDFX::INVALID_ID) {
        std::lock_guard<std::mutex> lock(mutex_);
        dfxDumper_.emplace(id, name);
    }
    ids.emplace_back(id);
#else
    ids.emplace_back(-1);
#endif
    return ids;
}

std::vector<int32_t> MediaXCollie::SetTimerTask(
    const std::string &name, uint32_t freezeTimeout, XcollieCallback freezeCallback, bool recovery)
{
    MEDIA_LOG_I("MediaXCollie::SetTimerTask in");
    std::vector<int32_t> ids;
#ifdef MEDIA_HICOLLIE_ENABLE
    MEDIA_LOG_I("MediaXCollie::SetTimerTask in MEDIA_HICOLLIE_ENABLE");
    unsigned int flag = HiviewDFX::XCOLLIE_FLAG_LOG | HiviewDFX::XCOLLIE_FLAG_NOOP;
    if (recovery) {
        flag |= HiviewDFX::XCOLLIE_FLAG_RECOVERY;
    }
    if (freezeTimeout != 0) {
        std::string freezeName = name;
        int32_t freezeId = HiviewDFX::XCollie::GetInstance().SetTimer(freezeName, freezeTimeout,
            freezeCallback, this, flag);
        if (freezeId != HiviewDFX::INVALID_ID) {
            std::lock_guard<std::mutex> lock(mutex_);
            dfxDumper_.emplace(freezeId, freezeName);
        }
        ids.emplace_back(freezeId);
    }
#else
    ids.emplace_back(-1);
#endif
    return ids;
}

std::vector<int32_t> MediaXCollie::SetTimerByLog(const std::string &name, uint32_t timeout)
{
    std::vector<int32_t> ids;
#ifdef MEDIA_HICOLLIE_ENABLE
    unsigned int flag = HiviewDFX::XCOLLIE_FLAG_LOG;
    int32_t id = HiviewDFX::XCollie::GetInstance().SetTimer(name, timeout, nullptr, this, flag);
    if (id != HiviewDFX::INVALID_ID) {
        std::lock_guard<std::mutex> lock(mutex_);
        dfxDumper_.emplace(id, name);
    }
    ids.emplace_back(id);
#else
    ids.emplace_back(-1);
#endif
    return ids;
}

void MediaXCollie::CancelTimer(int32_t id)
{
#ifdef MEDIA_HICOLLIE_ENABLE
    if (id != HiviewDFX::INVALID_ID) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (dfxDumper_.size() == 0) {
            return;
        }
        auto it = dfxDumper_.find(id);
        if (it != dfxDumper_.end()) {
            dfxDumper_.erase(it);
            return HiviewDFX::XCollie::GetInstance().CancelTimer(id);
        }
    }
#else
    (void)id;
    return;
#endif
}
} // namespace Media
} // namespace OHOS