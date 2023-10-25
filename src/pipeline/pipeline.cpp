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

#define HST_LOG_TAG "Pipeline"

#include "pipeline/pipeline.h"
#include <queue>
#include <stack>
#include "foundation/log.h"
#include "foundation/osal/thread/scoped_lock.h"
#include "foundation/utils/hitrace_utils.h"
#include "foundation/utils/steady_clock.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
void Pipeline::Init(EventReceiver* receiver, FilterCallback* callback)
{
    state_ = FilterState::INITIALIZED;
    eventReceiver_ = receiver;
    filterCallback_ = callback;
}

Status Pipeline::Prepare()
{
    state_ = FilterState::PREPARING;
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            auto rtv = (*it)->Prepare();
            FALSE_RETURN_V(rtv == Status::OK, rtv);
        }
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::Start()
{
    state_ = FilterState::RUNNING;
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            FALSE_RETURN_V((*it)->Start() == Status::OK, rtv);
        }
        return Status::OK;
    })
    return Status::OK;
}

Status Pipeline::Pause()
{
    if (state_ == FilterState::PAUSED) {
        return Status::OK;
    }
    if (state_ != FilterState::READY && state_ != FilterState::RUNNING) {
        return Status::ERROR_UNKNOWN;
    }
    state_ = FilterState::PAUSED;
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            if ((*it)->Pause() != Status::OK) {
                MEDIA_LOG_I("pause filter: " PUBLIC_LOG_S, (*it)->GetName().c_str());
            }
        }
        return Status::OK;
    })
    return Status::OK;
}

Status Pipeline::Resume()
{
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            MEDIA_LOG_I("Resume filter: " PUBLIC_LOG_S, (*it)->GetName().c_str());
            FALSE_RETURN_V((*it)->Resume() == Status::OK, rtv);
        }
        state_ = FilterState::RUNNING;
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::Stop()
{
    readyEventCnt_ = 0;
    state_ = FilterState::INITIALIZED;
    filtersToRemove_.clear();
    filtersToRemove_.reserve(filters_.size());
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            if (*it == nullptr) {
                MEDIA_LOG_E("Pipeline error: " PUBLIC_LOG_ZU, filters_.size());
                continue;
            }
            MEDIA_LOG_I("Stop filter: " PUBLIC_LOG_S, (*it)->GetName().c_str());
            PROFILE_BEGIN();
            auto rtv = (*it)->Stop();
            PROFILE_END("Stop finished for %s", (*it)->GetName().c_str());
            FALSE_RETURN_V(rtv == Status::OK, rtv);
        }
        MEDIA_LOG_I("Stop finished, filter number: " PUBLIC_LOG_ZU, filters_.size());
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::Flush()
{
    SYNC_TRACER();
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            MEDIA_LOG_I("Flush for filter: " PUBLIC_LOG_S, (*it)->GetName().c_str());
            (*it)->Flush();
        }
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::Release()
{
    state_ = FilterState::CREATED;
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        for (auto it = filters_.begin(); it != filters_.end(); ++it) {
            MEDIA_LOG_I("Release for filter: " PUBLIC_LOG_S, (*it)->GetName().c_str());
            (*it)->Release();
        }
        filters_.clear();
        filtersToRemove_.clear();
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::AddHeadFilters(std::vector<std::shared_ptr<Filter>> filtersIn)
{
    std::vector<Filter*> filtersToAdd;
    for (auto& filterIn : filtersIn) {
        bool matched = false;
        for (const auto& filter : filters_) {
            if (filterIn == filter) {
                matched = true;
                break;
            }
        }
        if (!matched) {
            filtersToAdd.push_back(filterIn);
        }
    }
    if (filtersToAdd.empty()) {
        MEDIA_LOG_I("filter already exists");
        return Status::OK;
    }
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        this->filters_.insert(this->filters_.end(), filtersToAdd.begin(), filtersToAdd.end());
    });
    InitFilters(filtersToAdd);
    return Status::OK;
}

Status Pipeline::RemoveFilter(std::shared_ptr<Filter> filter)
{
    JobUtils::SubmitJobOnce([&] {
        OSAL::AutoLock lock(mutex_);
        auto it = std::find_if(filters_.begin(), filters_.end(),
                               [&filter](const Filter* filterPtr) { return filterPtr == filter; });
        if (it != filters_.end()) {
            MEDIA_LOG_I("RemoveFilter " PUBLIC_LOG_S, (*it)->GetName().c_str());
            filters_.erase(it);
        }
        filter->Release()
        return Status::OK;
    });
    return Status::OK;
}

Status Pipeline::LinkFilters(std::shared_ptr<Filter> preFilter, std::vector<std::shared_ptr<Filter>> nextFilters, StreamType type)
{
    for(auto nextFilter : nextFilters) {
        preFilter->LinkNext(nextFilter, type);
    }
    return Status::OK;
}

Status Pipeline::UpdateFilters(std::shared_ptr<Filter> preFilter, std::vector<std::shared_ptr<Filter>> filters, StreamType type)
{
    for(auto nextFilter : nextFilters) {
        preFilter->UpdateNext(nextFilter, type);
    }
    return Status::OK;
}

Status Pipeline::UnLinkFilters(std::shared_ptr<Filter> preFilter, std::vector<std::shared_ptr<Filter>> filters, StreamType type)
{
    for(auto nextFilter : nextFilters) {
        preFilter->UnLinkNext(nextFilter, type);
    }
    return Status::OK;
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
