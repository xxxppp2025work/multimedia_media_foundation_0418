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

#define HST_LOG_TAG "FilterBase"

#include "pipeline/core/filter_base.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
FilterBase::FilterBase(std::string name, FilterType type)
    : name_(std::move(name)), filterType_(std::move(type))
{
}

Status FilterBase::Prepare()
{
    return Status::OK;
}

Status FilterBase::Start()
{
    return Status::OK;
}

Status FilterBase::Pause()
{
    return Status::OK;
}

Status FilterBase::Resume()
{
    return Status::OK;
}

Status FilterBase::Stop()
{
    return Status::OK;
}

Status FilterBase::Flush()
{
    return Status::OK;
}

Status FilterBase::Release()
{
    preFiltersMap_.clear();
    for (auto iter : nextFiltersMap_) {
        for (auto filter : *(iter.second)) {
            return (*filter)->Release();
        }
    }
    return Status::OK;
}

void FilterBase::SetParameter(std::shared_ptr<Meta>& meta)
{
    meta_ = meta;
}

void FilterBase::GetParameter(std::shared_ptr<Meta>& meta)
{
    meta = meta_;
}

Status FilterBase::LinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    auto bufferQueueProducer = nextFilter.GetInputBufferQueue();
    SetOutputBufferQueue(bufferQueueProducer);
    nextFilter->OnLinked(this, outType, meta_);
    auto iter = nextFiltersMap_.find(outType);
    if (iter != nextFiltersMap_.end()) {
        std::vector<std::shared_ptr<Filter>> filters = iter->second;
        filters.emplace_back(nextFilter);
    } else {
        std::vector<std::shared_ptr<Filter>> filters { nextFilter };
        nextFiltersMap_.emplace_back(outType, filters);
    }
    return Status::OK;
}

Status UpdateNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    nextFilter->OnUpdated(this, outType, meta_);
    return Status::OK;
}

Status FilterBase::UnLinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType)
{
    nextFilter->OnUnLinked(this, outType);
    auto iter = nextFiltersMap_.find(outType);
    if (iter != nextFiltersMap_.end()) {
        std::vector<std::shared_ptr<Filter>> filters = iter->second;
        filters.erase(nextFilter);
    }
    return Status::OK;
}

std::shared_ptr<BufferQueueProducer> FilterBase::GetInputBufferQueue(StreamType type)
{
    return bufferQue_;
};

FilterType FilterBase::GetFilterType()
{
    return filterType_;
};

Status FilterBase::OnLinked(std::shared_ptr<Filter> preFilter, StreamType inType, std::shared_ptr<Meta> meta)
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
    return Status::OK;
};

Status OnUpdated(std::shared_ptr<Meta> meta)
{
    meta_ = meta;
    return Status::OK;
}

Status FilterBase::OnUnLinked(std::shared_ptr<Filter> preFilter, StreamType inType)
{
    auto iter = preFiltersMap_.find(inType);
    if (iter != preFiltersMap_.end()) {
        std::vector<std::shared_ptr<Filter>> filters = iter->second;
        filters.erase(preFilter);
    }
    return Status::OK;
}

void FilterBase::SetOutputBufferQueue(std::shared_ptr<BufferQueueProducer> bufferQue)
{
    bufferQue_ = bufferQue
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
