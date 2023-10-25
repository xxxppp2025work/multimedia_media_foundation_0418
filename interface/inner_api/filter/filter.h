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

#ifndef HISTREAMER_PIPELINE_CORE_FILTER_BASE_H
#define HISTREAMER_PIPELINE_CORE_FILTER_BASE_H
#include <atomic>
#include <functional>
#include <list>
#include <memory>

#include "foundation/pre_defines.h"
#include "foundation/utils/constants.h"
#include "pipeline/core/error_code.h"
#include "pipeline/core/event.h"
#include "pipeline/core/filter.h"
#include "pipeline/core/filter_type.h"
#include "pipeline/core/port.h"
#include "plugin/core/plugin_info.h"
#include "plugin/core/base.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
enum class FilterType {
    FILTERTYPE_SOURCE,
    FILTERTYPE_DEMUXER,
    FILTERTYPE_AENC,
    FILTERTYPE_ADEC,
    FILTERTYPE_VENC,
    FILTERTYPE_VDEC,
    FILTERTYPE_MUXER,
    FILTERTYPE_ASINK,
    FILTERTYPE_FSINK,
    FILTERTYPE_MAX,
};

enum class StreamType {
    STREAMTYPE_PACKED,
    STREAMTYPE_ENCODED_AUDIO,
    STREAMTYPE_ENCODED_VIDEO,
    STREAMTYPE_RAW_AUDIO,
    STREAMTYPE_RAW_VIDEO,
    STREAMTYPE_SUBTITLE,
    STREAMTYPE_MAX,
};

enum class FilterCallBackCommand {
    NEXT_FILTER_NEEDED,
    NEXT_FILTER_REMOVED,
    NEXT_FILTER_UPDATE,
};

class EventReceiver {
public:
    virtual ~EventReceiver() = default;
    virtual void OnEvent(const Event& event) = 0;
};

class FilterCallback {
public:
    virtual ~FilterCallback() = default;
    virtual void OnCallback(std::shared_ptr<Filter> filter, const FilterCallBackCommand cmd, StreamType outType) = 0;
};

class Filter {
public:
    explicit FilterBase(std::string name);
    ~FilterBase() = default;
    void Init(EventReceiver* receiver, FilterCallback* callback);

    Status Prepare();

    Status Start();

    Status Pause();

    Status Resume();

    Status Stop();

    Status Flush();

    Status Release();

    void SetParameter(std::shared_ptr<Meta>& meta);

    void GetParameter(std::shared_ptr<Meta>& meta);

    Status LinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType);

    Status UpdateNext(std::shared_ptr<Filter> nextFilter, StreamType outType);

    Status UnLinkNext(std::shared_ptr<Filter> nextFilter, StreamType outType);

    std::shared_ptr<BufferQueueProducer> GetInputBufferQueue(StreamType type);

    FilterType GetFilterType();

protected:
    // meta include stream id, used in multiple audio track muxer.
    Status OnLinked(std::shared_ptr<Filter> preFilter, StreamType inType, std::shared_ptr<Meta> meta);

    Status OnUpdated(std::shared_ptr<Meta> meta);

    Status OnUnLinked(std::shared_ptr<Filter> preFilter, StreamType inType);

    void SetOutputBufferQueue(std::shared_ptr<BufferQueueProducer> bufferQue);

protected:
    std::shared_ptr<BufferQueueProducer> bufferQue_;

    std::shared_ptr<Meta> meta_;

    FilterType filterType_ {FilterType::NONE};

    std::map<StreamType, std::shared_ptr<Filter>> preFiltersMap_;

    std::map<StreamType, std::shared_ptr<Filter>> nextFiltersMap_;
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
#endif
