/*
 * Copyright (c) 2021-2021 Huawei Device Co., Ltd.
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

#ifndef HISTREAMER_PIPELINE_CORE_EVENT_H
#define HISTREAMER_PIPELINE_CORE_EVENT_H

#include <string>
#include <map>
#include <cstdint>
#include "plugin/common/any.h"

namespace OHOS {
namespace Media {
// 各个组件向Pipeline报告的事件类型
enum struct EventType : uint32_t {
    EVENT_READY = 0,
    EVENT_AUDIO_PROGRESS, // unit is HST_TIME_BASE
    EVENT_VIDEO_PROGRESS, // unit is HST_TIME_BASE
    EVENT_COMPLETE,
    EVENT_ERROR,
    EVENT_PLUGIN_ERROR,
    EVENT_PLUGIN_EVENT,
    EVENT_BUFFERING,
    EVENT_BUFFER_PROGRESS,
    EVENT_DECODER_ERROR,
    EVENT_RESOLUTION_CHANGE,
    EVENT_VIDEO_RENDERING_START,
    EVENT_IS_LIVE_STREAM,
    EVENT_AV_SYNC_METRICS // 音画同步统计信息
};

struct Event {
    std::string srcFilter;
    EventType type;
    Plugin::Any param;
};

// 音画同步统计信息
struct AVSyncMetrics {
    uint64_t syncErrorCount {0};           // 音画不同步次数
    uint64_t totalSyncErrorDuration {0};   // 总不同步时长（单位：HST_TIME_BASE）
    uint64_t renderFrameCount {0};         // 渲染帧数
    uint64_t discardFrameCount {0};        // 丢帧数
    float dropRate {0.0f};                 // 丢帧率
    int64_t maxDiff {0};                   // 最大时间差（单位：HST_TIME_BASE）
    int64_t avgDiff {0};                   // 平均时间差（单位：HST_TIME_BASE）
    uint64_t keyFrameDropCount {0};        // 关键帧丢帧数
    std::string description;               // 描述信息
};

const char* GetEventName(EventType type);
} // namespace Media
} // namespace OHOS
#endif
