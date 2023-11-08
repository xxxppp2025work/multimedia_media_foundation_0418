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

#define HST_LOG_TAG "Filter"

#include "filter/filter.h"
#include <algorithm>

namespace OHOS {
namespace Media {
namespace Pipeline {
Filter::Filter(std::string name, FilterType type)
    : name_(std::move(name)), filterType_(std::move(type))
{
}

void Filter::Init(const std::shared_ptr<EventReceiver>& receiver, const std::shared_ptr<FilterCallback>& callback)
{
    receiver_ = receiver;
    callback_ = callback;
    asFilterLinkCallback_ = std::dynamic_pointer_cast<FilterLinkCallback>(shared_from_this());
}

Status Filter::Prepare()
{
    return Status::OK;
}

Status Filter::Start()
{
    return Status::OK;
}

Status Filter::Pause()
{
    return Status::OK;
}

Status Filter::Resume()
{
    return Status::OK;
}

Status Filter::Stop()
{
    return Status::OK;
}

Status Filter::Flush()
{
    return Status::OK;
}

Status Filter::Release()
{
    for (auto iter : nextFiltersMap_) {
        for (auto filter : iter.second) {
            return filter->Release();
        }
    }
    nextFiltersMap_.clear();
    return Status::OK;
}

void Filter::SetParameter(const std::shared_ptr<Meta>& meta)
{
    meta_ = meta;
}

void Filter::GetParameter(std::shared_ptr<Meta>& meta)
{
    meta = meta_;
}

Status Filter::LinkNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType)
{
    nextFilter->OnLinked(outType, meta_, asFilterLinkCallback_);
    auto iter = nextFiltersMap_.find(outType);
    if (iter != nextFiltersMap_.end()) {
        iter->second.emplace_back(nextFilter);
    } else {
        std::vector<std::shared_ptr<Filter>> filters { nextFilter };
        nextFiltersMap_[outType] = filters;
    }
    return Status::OK;
}

Status Filter::UpdateNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType)
{
    nextFilter->OnUpdated(outType, meta_, asFilterLinkCallback_);
    return Status::OK;
}

Status Filter::UnLinkNext(const std::shared_ptr<Filter>& nextFilter, StreamType outType)
{
    nextFilter->OnUnLinked(outType, asFilterLinkCallback_);

    auto iter = nextFiltersMap_.find(outType);
    if (iter != nextFiltersMap_.end()) {
        auto toRemove = std::find(iter->second.begin(), iter->second.end(), nextFilter);
        iter->second.erase(toRemove);
    }

    return Status::OK;
}

FilterType Filter::GetFilterType()
{
    return filterType_;
};

Status Filter::OnLinked(StreamType inType, const std::shared_ptr<Meta>& meta, const std::shared_ptr<FilterLinkCallback>& callback)
{
    auto iter = linkCallbackMaps_.find(inType);
    if (iter != linkCallbackMaps_.end()) {
        linkCallbackMaps_[inType].emplace_back(callback);
    } else {
        std::vector<std::shared_ptr<FilterLinkCallback>> callbacks {callback};
        linkCallbackMaps_[inType] = callbacks;
    }
    meta_ = meta;

    return Status::OK;
};

Status Filter::OnUpdated(StreamType inType, const std::shared_ptr<Meta>& meta, const std::shared_ptr<FilterLinkCallback>& callback)
{
    meta_ = meta;

    // linkCallbackMaps_[inType] = callback;

    return Status::OK;
}

Status Filter::OnUnLinked(StreamType inType, const std::shared_ptr<FilterLinkCallback>& callback)
{
    // linkCallbackMaps_[inType] = callback;

    return Status::OK;
}

} // namespace Pipeline
} // namespace Media
} // namespace OHOS
