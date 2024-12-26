/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#ifndef HISTREAMER_PERFORMANCE_UTILS_H
#define HISTREAMER_PERFORMANCE_UTILS_H

#include <list>
#include <chrono>
#include <memory>
#include "plugin/plugin_time.h"
#include "common/log.h"

namespace OHOS {
namespace Media {
#define GET_EXPR_TIME(expr)                                                               \
    [&]()->int64_t {                                                                      \
        auto start = std::chrono::high_resolution_clock::now();                           \
        expr;                                                                             \
        auto end = std::chrono::high_resolution_clock::now();                             \
        return std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count(); \
    }()

class PerformanceDetectorQueue {
public:
    PerformanceDetectorQueue();

    PerformanceDetectorQueue(int32_t limit, bool hasExtra) : limit_(limit), hasExtra_(hasExtra) {}

    virtual ~PerformanceDetectorQueue() {}

    virtual void PushBuffer(int32_t extra = 0) = 0;

    virtual float GetAverageFrameRate(bool needCheckLimit = false)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        CheckLimit(needCheckLimit ? Plugins::GetCurrentMillisecond() : 0);
        FALSE_RETURN_V(!list_.empty(), 0.0f);
        return static_cast<float>(GetTotalTime()) / static_cast<float>(list_.size());
    }

    virtual float GetAverageExtra(bool needCheckLimit = false)
    {
        FALSE_RETURN_V(hasExtra_, 0);
        std::unique_lock<std::mutex> lock(mutex_);
        CheckLimit(needCheckLimit ? Plugins::GetCurrentMillisecond() : 0);
        FALSE_RETURN_V(!list_.empty(), 0);
        int64_t extraSum = 0;
        for (auto it = list_.begin(); it != list_.end(); it++) {
            extraSum += it->second;
        }
        return static_cast<float>(extraSum) / static_cast<float>(list_.size());
    }

    virtual int32_t GetMinExtra(bool needCheckLimit = false)
    {
        FALSE_RETURN_V(hasExtra_, 0);
        std::unique_lock<std::mutex> lock(mutex_);
        CheckLimit(needCheckLimit ? Plugins::GetCurrentMillisecond() : 0);
        FALSE_RETURN_V(!list_.empty(), 0);
        int32_t minExtra = INT32_MAX;
        for (auto it = list_.begin(); it != list_.end(); it++) {
            minExtra = std::min(it->second, minExtra);
        }
        return minExtra;
    }

    virtual int32_t GetMaxExtra(bool needCheckLimit = false)
    {
        FALSE_RETURN_V(hasExtra_, 0);
        std::unique_lock<std::mutex> lock(mutex_);
        CheckLimit(needCheckLimit ? Plugins::GetCurrentMillisecond() : 0);
        FALSE_RETURN_V(!list_.empty(), 0);
        int32_t maxExtra = INT32_MIN;
        for (auto it = list_.begin(); it != list_.end(); it++) {
            maxExtra = std::max(it->second, maxExtra);
        }
        return maxExtra;
    }

    virtual size_t GetFrameCount(bool needCheckLimit = false)
    {
        std::unique_lock<std::mutex> lock(mutex_);
        CheckLimit(needCheckLimit ? Plugins::GetCurrentMillisecond() : 0);
        return list_.size();
    }

    virtual void Flush()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        list_.clear();
    }

    enum Type : int32_t {
        INVALID = 0,
        TIME_LIMIT,
        CAPACITY_LIMIT,
        MAX,
    };

protected:
    virtual void CheckLimit(int64_t sysTimeMs = 0)
    {
        (void)sysTimeMs;
    }

    virtual int64_t GetTotalTime()
    {
        FALSE_RETURN_V(!list_.empty(), 0);
        return list_.back().first - list_.front().first;
    }

    static constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, LOG_DOMAIN_FOUNDATION, "PerformanceDetector" };
    static const int64_t SECOND_DIV_MS = 1000;

    std::mutex mutex_{};
    int32_t limit_{ 0 };
    bool hasExtra_{ false };
    std::list<std::pair<int64_t, int32_t>> list_{};
};

class TimeLimitBufferQueue : public PerformanceDetectorQueue {
public:
    using PerformanceDetectorQueue::PerformanceDetectorQueue;

    void PushBuffer(int32_t extra = 0) override
    {
        std::unique_lock<std::mutex> lock(mutex_);
        auto curSysTimeMs = Plugins::GetCurrentMillisecond();
        CheckLimit(curSysTimeMs);
        list_.push_back({ curSysTimeMs, extra });
    }

protected:
    void CheckLimit(int64_t sysTimeMs = 0) override
    {
        FALSE_RETURN(sysTimeMs > 0 && !list_.empty());
        auto leftBoundary = sysTimeMs - limit_ * SECOND_DIV_MS;
        auto it = list_.begin();
        while (it != list_.end() && it->first < leftBoundary) {
            it++;
        }
        if (it != list_.begin()) {
            list_.erase(list_.begin(), it);
        }
    }
};

class CapacityLimitBufferQueue : public PerformanceDetectorQueue {
public:
    using PerformanceDetectorQueue::PerformanceDetectorQueue;

    void PushBuffer(int32_t extra = 0) override
    {
        FALSE_RETURN(limit_ > 0);
        std::unique_lock<std::mutex> lock(mutex_);
        auto curSysTimeMs = Plugins::GetCurrentMillisecond();
        CheckLimit(curSysTimeMs);
        if (list_.size() >= limit_) {
            list_.pop_front();
        }
        list_.push_back({ curSysTimeMs, extra });
    }
};

class PerformanceDetectorQueueFactory {
public:
    static std::shared_ptr<PerformanceDetectorQueue> Create(
        CapacityLimitBufferQueue::Type type, int32_t limit, bool hasExtra = false)
    {
        switch (type) {
            case PerformanceDetectorQueue::Type::TIME_LIMIT:
                return std::make_shared<TimeLimitBufferQueue>(limit, hasExtra);
            case PerformanceDetectorQueue::Type::CAPACITY_LIMIT:
                return std::make_shared<CapacityLimitBufferQueue>(limit, hasExtra);
            default:
                MEDIA_LOG_W("Invalid type, create performance monitor queue error");
                return nullptr;
        }
    }

protected:
    static constexpr OHOS::HiviewDFX::HiLogLabel LABEL = { LOG_CORE, LOG_DOMAIN_FOUNDATION,
        "PerformanceDetectorFactory" };
};
}  // namespace Media
}  // namespace OHOS
#endif  // HISTREAMER_PERFORMANCE_UTILS_H