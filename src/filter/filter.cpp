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

namespace OHOS {
namespace Media {
namespace Pipeline {
Filter::Filter(std::string name, FilterType type)
    : name_(std::move(name)), filterType_(std::move(type))
{
}

void Filter::Init(std::shared_ptr<EventReceiver> receiver, std::shared_ptr<FilterCallback> callback)
{
    receiver_ = receiver;
    callback_ = callback;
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
    preFiltersMap_.clear();
    for (auto iter : nextFiltersMap_) {
        for (auto filter : *(iter.second)) {
            return (*filter)->Release();
        }
    }
    return Status::OK;
}

void Filter::SetParameter(std::shared_ptr<Meta>& meta)
{
    meta_ = meta;
}

void Filter::GetParameter(std::shared_ptr<Meta>& meta)
{
    meta = meta_;
}

Status Filter::LinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    nextFilter->OnLinked(outType, meta_, this);
    return Status::OK;
}

Status Filter::UpdateNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    nextFilter->OnUpdated(outType, meta_, this);
    return Status::OK;
}

Status Filter::UnLinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    nextFilter->OnUnLinked(this, outType);
    /*
    Codes below may be implemented in [this->OnUnlinkedResult]
        auto iter = nextFiltersMap_.find(outType);
        if (iter != nextFiltersMap_.end()) {
            std::vector<std::shared_ptr<Filter>> filters = iter->second;
            filters.erase(nextFilter);
        }
    */
    return Status::OK;
}

FilterType Filter::GetFilterType()
{
    return filterType_;
};

Status Filter::OnLinked(StreamType inType, std::shared_ptr<Meta> meta, FilterLinkedCallback* callback)
{
    auto iter = preFiltersMap_.find(inType);
    if (iter != preFiltersMap_.end()) {
        std::vector<std::shared_ptr<Filter>> filters = iter->second;
        filters.emplace_back(preFilter);
    } else {
        std::vector<std::shared_ptr<Filter>> filters { preFilter };
        preFiltersMap_.emplace_back(inType, filters);
    }
    meta_ = meta;

    linkCallbackMaps_[inType] = callback;
    linkState_ = FilterLinkState::STATE_LINKED;

    return Status::OK;
};

Status Filter::OnUpdated(StreamType inType, std::shared_ptr<Meta> meta, FilterUpdatedCallback* callback)
{
    meta_ = meta;

    linkCallbackMaps_[inType] = callback;
    linkState_ = FilterLinkState::STATE_UPDATED;

    return Status::OK;
}

Status Filter::OnUnLinked(StreamType inType, FilterUnLinkedCallback* callback)
{
    auto iter = preFiltersMap_.find(inType);
    if (iter != preFiltersMap_.end()) {
        std::vector<std::shared_ptr<Filter>> filters = iter->second;
        filters.erase(preFilter);
    }

    linkCallbackMaps_[inType] = callback;
    linkState_ = FilterLinkState::STATE_UNLINKED;

    return Status::OK;
}

void Filter::SetOutputBufferQueue(std::shared_ptr<BufferQueueProducer> bufferQue)
{
    bufferQue_ = bufferQue
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
