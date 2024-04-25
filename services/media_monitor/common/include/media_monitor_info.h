/*
 * Copyright (c) 2021-2024 Huawei Device Co., Ltd.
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

#ifndef I_MEDIA_MONITOR_INFO_H
#define I_MEDIA_MONITOR_INFO_H

#include <string>

namespace OHOS {
namespace MediaMonitor {

enum ModuleId {
    AUDIO,
    MEDIA,
};

enum EventId {
    // FAULT_EVENT
    LOAD_CONFIG_ERROR,
    AUDIO_SERVICE_STARTUP_ERROR,
    AUDIO_STREAM_EXHAUSTED_STATS,
    AUDIO_STREAM_CREATE_ERROR_STATS,
    // AGGREGATION_EVENT
    BACKGROUND_SILENT_PLAYBACK,
    AUDIO_STREAM_UTILIZATION_STATS,
    AUDIO_DEVICE_UTILIZATION_STATS,
    BT_UTILIZATION_STATS,
    PERFORMANCE_UNDER_OVERRUN_STATS,
    PLAYBACK_VOLUME_STATS,
    MUTED_CAPTURE_STATS,
    // BEHAVIOR_EVENT
    DEVICE_CHANGE,
    HEADSET_CHANGE,
    VOLUME_CHANGE,
    STREAM_CHANGE,
    AUDIO_ROUTE_CHANGE,
    AUDIO_PIPE_CHANGE,
    AUDIO_FOCUS_MIGRATE,
    SET_FORCE_USE_AUDIO_DEVICE,

    // just for capturer mute status change
    CAPTURE_MUTE_STATUS_CHANGE,
};

enum EventType {
    FAULT_EVENT,
    BEHAVIOR_EVENT,
    FREQUENCY_AGGREGATION_EVENT,
    DURATION_AGGREGATION_EVENT,
};

struct MonitorDeviceInfo {
    int32_t deviceType = -1;
    std::string deviceName = "";
    std::string address = "";
    int32_t deviceCategory = -1;
};

enum State {
    /** INVALID */
    INVALID = -1,
    /** New */
    NEW,
    /** Prepared */
    PREPARED,
    /** Running */
    RUNNING,
    /** Stopped */
    STOPPED,
    /** Released */
    RELEASED,
    /** Paused */
    PAUSED,
    /** Stopping */
    STOPPING
};

enum AudioConfigType {
    AUDIO_CONVERTER_CONFIG,
    AUDIO_DEVICE_PRIVACY,
    AUDIO_EFFECT_CONFIG,
    AUDIO_INTERRUPT_POLICY_CONFIG,
    AUDIO_STRATEGY_ROUTER,
    AUDIO_TONE_DTMF_CONFIG,
    AUDIO_USAGE_STRATEGY,
    AUDIO_VOLUME_CONFIG,
};

enum ServiceId {
    AUDIO_SERVER_ID = 3001,
    AUDIO_POLICY_SERVICE_ID = 3009,
};

enum ServiceType {
    AUDIO_SERVER,
    AUDIO_POLICY_SERVER,
    AUDIO_INTERRUPT_SERVER,
    AUDIO_POLICY_SERVICE,
};

enum PerferredType {
    MEDIA_RENDER,
    CALL_RENDER,
    CALL_CAPTURE,
    RING_RENDER,
    RECORD_CAPTURE,
    TONE_RENDER,
};

enum FocusDirection {
    LOCAL,
    ROMOTE,
};

enum PipeChangeReason {
    DEVICE_CHANGE_FROM_FAST,
};
} // namespace MediaMonitor
} // namespace OHOS

#endif // I_MEDIA_MONITOR_INFO_H