/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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

#include "media_monitor_policy.h"
#include "log.h"

namespace OHOS {
namespace Media {
namespace MediaMonitor {

static constexpr int32_t INITIAL_VALUE = 1;
static constexpr int32_t REQUIRE_WRITE_TIME = 1000;

MediaMonitorPolicy::MediaMonitorPolicy()
    : mediaEventBaseWriter_(MediaEventBaseWriter::GetMediaEventBaseWriter())
{
    StartTimeThread();
}

MediaMonitorPolicy::~MediaMonitorPolicy()
{
    MEDIA_LOG_D("MediaMonitorPolicy::~MediaMonitorPolicy");
    StopTimeThread();
}

void MediaMonitorPolicy::TimeFunc()
{
    while (startThread_.load(std::memory_order_acquire)) {
        curruntTime_ = TimeUtils::GetCurSec();
        MEDIA_LOG_D("MediaMonitorPolicy::~MediaMonitorPolicy");
        std::this_thread::sleep_for(std::chrono::hours(24));
        ToHiSysEvent();
    }
}

void MediaMonitorPolicy::StartTimeThread()
{
    timeThread_ = std::make_unique<std::thread>(&MediaMonitorPolicy::TimeFunc, this);
    pthread_setname_np(timeThread_->native_handle(), "MMLoopThread");
}

void MediaMonitorPolicy::StopTimeThread()
{
    startThread_.store(false, std::memory_order_release);
}

void MediaMonitorPolicy::WriteEvent(EventId eventId, std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("Write event");
    if (bean == nullptr) {
        MEDIA_LOG_E("eventBean is nullptr");
        return;
    }
    if (bean->GetEventType() == BEHAVIOR_EVENT) {
        WriteBehaviorEvent(eventId, bean);
    } else if (bean->GetEventType() == FAULT_EVENT) {
        WriteFaultEvent(eventId, bean);
    } else {
        WriteAggregationEvent(eventId, bean);
    }
}

void MediaMonitorPolicy::WriteBehaviorEvent(EventId eventId, std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("Write behavior event");
    switch (eventId) {
        case DEVICE_CHANGE:
            mediaEventBaseWriter_.WriteDeviceChange(bean);
            break;
        case HEADSET_CHANGE:
            mediaEventBaseWriter_.WriteHeasetChange(bean);
            break;
        case STREAM_CHANGE:
            mediaEventBaseWriter_.WriteStreamChange(bean);
            break;
        case VOLUME_CHANGE:
            mediaEventBaseWriter_.WriteVolumeChange(bean);
            break;
        case AUDIO_ROUTE_CHANGE:
            mediaEventBaseWriter_.WriteAudioRouteChange(bean);
            break;
        case AUDIO_PIPE_CHANGE:
            mediaEventBaseWriter_.WriteAudioPipeChange(bean);
            break;
        case AUDIO_FOCUS_MIGRATE:
            mediaEventBaseWriter_.WriteFocusMigrate(bean);
            break;
        case SET_FORCE_USE_AUDIO_DEVICE:
            mediaEventBaseWriter_.WriteSetForceDevice(bean);
            break;
        default:
            break;
    }
}

void MediaMonitorPolicy::WriteFaultEvent(EventId eventId, std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("Write fault event");
    switch (eventId) {
        case LOAD_CONFIG_ERROR:
            mediaEventBaseWriter_.WriteLoadConfigError(bean);
            break;
        case AUDIO_SERVICE_STARTUP_ERROR:
            mediaEventBaseWriter_.WriteAudioStartupError(bean);
            break;
        default:
            break;
    }
}

void MediaMonitorPolicy::WriteAggregationEvent(EventId eventId, std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("Write aggregation event");
    switch (eventId) {
        case AUDIO_STREAM_EXHAUSTED_STATS:
            mediaEventBaseWriter_.WriteStreamExhastedError(bean);
            break;
        case AUDIO_STREAM_CREATE_ERROR_STATS:
            mediaEventBaseWriter_.WriteStreamCreateError(bean);
            break;
        case BACKGROUND_SILENT_PLAYBACK:
            mediaEventBaseWriter_.WriteBackgoundSilentPlayback(bean);
            break;
        case AUDIO_STREAM_UTILIZATION_STATS:
            mediaEventBaseWriter_.WriteStreamStatistic(bean);
            break;
        case AUDIO_DEVICE_UTILIZATION_STATS:
             mediaEventBaseWriter_.WriteDeviceStatistic(bean);
            break;
        case BT_UTILIZATION_STATS:
            mediaEventBaseWriter_.WriteBtUsageStatistic(bean);
            break;
        case PERFORMANCE_UNDER_OVERRUN_STATS:
            mediaEventBaseWriter_.WriteUnderrunStatistic(bean);
            break;
        case PLAYBACK_VOLUME_STATS:
            mediaEventBaseWriter_.WritePlaybackVolume(bean);
            break;
        case MUTED_CAPTURE_STATS:
            mediaEventBaseWriter_.WriteMutedCapture(bean);
            break;
        default:
            break;
    }
}

void MediaMonitorPolicy::HandDeviceUsageToEventVector(std::shared_ptr<EventBean> &deviceUsage)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector");
    if (deviceUsage == nullptr) {
        MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector deviceUsage is nullpr");
        return;
    }
    bool isInEventMap = false;
    auto isExist = [&deviceUsage](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == AUDIO_DEVICE_UTILIZATION_STATS &&
            deviceUsage->GetIntValue("IS_PLAYBACK") == eventBean->GetIntValue("IS_PLAYBACK") &&
            deviceUsage->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            deviceUsage->GetIntValue("DEVICE_TYPE") == eventBean->GetIntValue("DEVICE_TYPE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector eventVector_ size %{public}d", eventVector_.size());
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t duration = (*it)->GetIntValue("DURATION") + deviceUsage->GetIntValue("DURATION");
        MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector DURATION = %{public}d, STREAMTYPE = %{public}d, DEVICETYPE = %{public}d", duration, (*it)->GetIntValue("STREAM_TYPE"), (*it)->GetIntValue("DEVICE_TYPE"));
        (*it)->UpdateIntMap("DURATION", duration);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector after DURATION = %{public}d, STREAMTYPE = %{public}d, DEVICETYPE = %{public}d", (*it)->GetIntValue("DURATION"), (*it)->GetIntValue("STREAM_TYPE"), (*it)->GetIntValue("DEVICE_TYPE"));
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector isInEventMap is false enter");
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::AUDIO_DEVICE_UTILIZATION_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("STREAM_TYPE", deviceUsage->GetIntValue("STREAM_TYPE"));
        eventBean->Add("DEVICE_TYPE", deviceUsage->GetIntValue("DEVICE_TYPE"));
        eventBean->Add("IS_PLAYBACK", deviceUsage->GetIntValue("IS_PLAYBACK"));
        eventBean->Add("DURATION", deviceUsage->GetUint64Value("DURATION"));
        MEDIA_LOG_I("MediaMonitorPolicy HandDeviceUsageToEventVector first DURATION = %{public}llu, STREAMTYPE = %{public}d, DEVICETYPE = %{public}d", eventBean->GetUint64Value("DURATION"), eventBean->GetIntValue("STREAM_TYPE"), eventBean->GetIntValue("DEVICE_TYPE"));
        AddToEventVector(eventBean);
    }
}

void MediaMonitorPolicy::HandBtUsageToEventVector(std::shared_ptr<EventBean> &btUsage)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector");
    if (btUsage == nullptr) {
        MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector btUsage is nullpr");
        return;
    }
    bool isInEventMap = false;
    auto isExist = [&btUsage](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == BT_UTILIZATION_STATS &&
            btUsage->GetIntValue("BT_TYPE") == eventBean->GetIntValue("BT_TYPE") &&
            btUsage->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            btUsage->GetIntValue("IS_PLAYBACK") == eventBean->GetIntValue("IS_PLAYBACK")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector eventVector_ size %{public}d", eventVector_.size());
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t duration = (*it)->GetIntValue("DURATION") + btUsage->GetIntValue("DURATION");
        MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector DURATION = %{public}d, BT_TYPE = %{public}d, STREAM_TYPE = %{public}d", duration, (*it)->GetIntValue("BT_TYPE"), (*it)->GetIntValue("STREAM_TYPE"));
        (*it)->UpdateIntMap("DURATION", duration);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector after DURATION = %{public}llu, STREAM_TYPE = %{public}d, BT_TYPE = %{public}d", (*it)->GetUint64Value("DURATION"), (*it)->GetIntValue("STREAM_TYPE"), (*it)->GetIntValue("BT_TYPE"));
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector isInEventMap is false enter");
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::BT_UTILIZATION_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("BT_TYPE", btUsage->GetIntValue("BT_TYPE"));
        eventBean->Add("IS_PLAYBACK", btUsage->GetIntValue("IS_PLAYBACK"));
        eventBean->Add("STREAM_TYPE", btUsage->GetIntValue("STREAM_TYPE"));
        eventBean->Add("DURATION", btUsage->GetUint64Value("DURATION"));
        MEDIA_LOG_I("MediaMonitorPolicy HandBtUsageToEventVector first DURATION = %{public}llu, STREAMTYPE = %{public}d, BT_TYPE = %{public}d", eventBean->GetUint64Value("DURATION"), eventBean->GetIntValue("STREAM_TYPE"), eventBean->GetIntValue("BT_TYPE"));
        AddToEventVector(eventBean);
        WriteEvent(eventBean->GetEventId(), eventBean);
    }
}

void MediaMonitorPolicy::HandStreamUsageToEventVector(std::shared_ptr<EventBean> &streamUsage)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector");
    if (streamUsage == nullptr) {
        MEDIA_LOG_E("MediaMonitorPolicy HandStreamUsageToEventVector streamUsage is nullpr");
        return;
    }
    bool isInEventMap = false;
    auto isExist = [&streamUsage](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == AUDIO_STREAM_UTILIZATION_STATS &&
            streamUsage->GetIntValue("PIPE_TYPE") == eventBean->GetIntValue("PIPE_TYPE") &&
            streamUsage->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            streamUsage->GetIntValue("IS_PLAYBACK") == eventBean->GetIntValue("IS_PLAYBACK") &&
            streamUsage->GetStringValue("APP_NAME") == eventBean->GetStringValue("APP_NAME") &&
            streamUsage->GetIntValue("SAMPLE_RATE") == eventBean->GetIntValue("SAMPLE_RATE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector eventVector_ size %{public}d", eventVector_.size());
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t duration = (*it)->GetIntValue("DURATION") + streamUsage->GetIntValue("DURATION");
        MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector DURATION = %{public}d", duration);
        (*it)->UpdateIntMap("DURATION", duration);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector after DURATION = %{public}llu", (*it)->GetUint64Value("DURATION"));
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector isInEventMap is false enter");
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::AUDIO_STREAM_UTILIZATION_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("PIPE_TYPE", streamUsage->GetIntValue("PIPE_TYPE"));
        eventBean->Add("IS_PLAYBACK", streamUsage->GetIntValue("IS_PLAYBACK"));
        eventBean->Add("STREAM_TYPE", streamUsage->GetIntValue("STREAM_TYPE"));
        eventBean->Add("SAMPLE_RATE", streamUsage->GetIntValue("SAMPLE_RATE"));
        eventBean->Add("APP_NAME", streamUsage->GetStringValue("APP_NAME"));
        eventBean->Add("DURATION", streamUsage->GetUint64Value("DURATION"));
        MEDIA_LOG_I("MediaMonitorPolicy HandStreamUsageToEventVector first DURATION = %{public}llu", eventBean->GetUint64Value("DURATION"));
        AddToEventVector(eventBean);
    }
}

void MediaMonitorPolicy::HandleVolumeToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector");
    if (bean == nullptr) {
        MEDIA_LOG_E("MediaMonitorPolicy HandleVolumeToEventVector bean is nullpr");
        return;
    }
    bool isInEventMap = false;
    auto isExist = [&bean](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == PLAYBACK_VOLUME_STATS &&
            bean->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("LEVEL") == eventBean->GetIntValue("LEVEL") &&
            bean->GetIntValue("DEVICE_TYPE") == eventBean->GetIntValue("DEVICE_TYPE")) {
            MEDIA_LOG_D("MediaMonitorPolicy HandleVolumeToEventVector lamda return true");
            return true;
        }
        return false;
    };

    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector eventVector_ size %{public}d", eventVector_.size());
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t duration = (*it)->GetIntValue("DURATION") + bean->GetIntValue("DURATION");
        MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector DURATION = %{public}d", duration);
        (*it)->UpdateIntMap("DURATION", duration);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector after DURATION = %{public}llu", (*it)->GetUint64Value("DURATION"));
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        MEDIA_LOG_D("MediaMonitorPolicy HandleVolumeToEventVector isInEventMap is false enter");
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::PLAYBACK_VOLUME_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
        eventBean->Add("LEVEL", bean->GetIntValue("LEVEL"));
        eventBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICE_TYPE"));
        eventBean->Add("DURATION", bean->GetUint64Value("DURATION"));
        MEDIA_LOG_I("MediaMonitorPolicy HandleVolumeToEventVector first DURATION = %{public}llu, STREAM_TYPE = %{public}d, DEVICE_TYPE = %{public}d", eventBean->GetUint64Value("DURATION"), eventBean->GetIntValue("STREAM_TYPE"), eventBean->GetIntValue("DEVICE_TYPE"));
        AddToEventVector(eventBean);
    }
}

void MediaMonitorPolicy::HandleCaptureMutedToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandleCaptureMutedToEventVector");
    if (bean == nullptr) {
        MEDIA_LOG_E("MediaMonitorPolicy HandleCaptureMutedToEventVector bean is nullpr");
        return;
    }
    bool isInEventMap = false;
    auto isExist = [&bean](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == MUTED_CAPTURE_STATS &&
            bean->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("STREAMID") == eventBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("DEVICE_TYPE") == eventBean->GetIntValue("DEVICE_TYPE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandleCaptureMutedToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    MEDIA_LOG_I("MediaMonitorPolicy HandleCaptureMutedToEventVector eventVector_ size %{public}d", eventVector_.size());
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t duration = (*it)->GetIntValue("DURATION") + bean->GetIntValue("DURATION");
        MEDIA_LOG_D("MediaMonitorPolicy HandleCaptureMutedToEventVector DURATION = %{public}d", duration);
        (*it)->UpdateIntMap("DURATION", duration);
        isInEventMap = true;
        MEDIA_LOG_D("MediaMonitorPolicy HandleCaptureMutedToEventVector after DURATION = %{public}d", (*it)->GetIntValue("DURATION"));
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandleCaptureMutedToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        MEDIA_LOG_D("MediaMonitorPolicy HandleCaptureMutedToEventVector isInEventMap is false enter");
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::MUTED_CAPTURE_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
        eventBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
        eventBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICE_TYPE"));
        eventBean->Add("DURATION", bean->GetUint64Value("DURATION"));
        MEDIA_LOG_I("MediaMonitorPolicy HandleCaptureMutedToEventVector first DURATION = %{public}llu, STREAM_TYPE = %{public}d, DEVICE_TYPE = %{public}d", eventBean->GetUint64Value("DURATION"), eventBean->GetIntValue("STREAM_TYPE"), eventBean->GetIntValue("DEVICE_TYPE"));
        AddToEventVector(eventBean);
    }
}

void MediaMonitorPolicy::HandleExhaustedToEventVector(const std::string &appName)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandExhaustedToEventMap");
    bool isInEventMap = false;
    auto isExist = [&appName](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == AUDIO_STREAM_EXHAUSTED_STATS &&
            appName == eventBean->GetStringValue("DUBIOUS_APP")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandleExhaustedToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t num = (*it)->GetIntValue("TIMES");
        MEDIA_LOG_I("MediaMonitorPolicy HandExhaustedToEventMap before TIMES = %{public}d, DUBIOUS_APP = %{public}s", num, (*it)->GetStringValue("DUBIOUS_APP").c_str());
        (*it)->UpdateIntMap("TIMES", ++num);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandExhaustedToEventMap after TIMES = %{public}d, DUBIOUS_APP = %{public}s", num, (*it)->GetStringValue("DUBIOUS_APP").c_str());
    }
    MEDIA_LOG_I("MediaMonitorPolicy HandExhaustedToEventMap isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::AUDIO_STREAM_EXHAUSTED_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("DUBIOUS_APP", appName);
        eventBean->Add("TIMES", INITIAL_VALUE);
        AddToEventVector(eventBean);
        MEDIA_LOG_I("MediaMonitorPolicy HandExhaustedToEventMap first num = %{public}d, DUBIOUS_APP = %{public}s", INITIAL_VALUE, eventBean->GetStringValue("DUBIOUS_APP").c_str());
    }
}

void MediaMonitorPolicy::HandleCreateErrorToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector");
    bool isInEventMap = false;
    auto isExist = [&bean](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == AUDIO_STREAM_CREATE_ERROR_STATS &&
            bean->GetStringValue("APP_NAME") == eventBean->GetStringValue("APP_NAME") &&
            bean->GetIntValue("IS_PLAYBACK") == eventBean->GetIntValue("IS_PLAYBACK") &&
            bean->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("ERROR_CODE") == eventBean->GetIntValue("ERROR_CODE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t num = (*it)->GetIntValue("TIMES");
        MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector before TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
        (*it)->UpdateIntMap("TIMES", ++num);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector after TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
    }

    MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::AUDIO_STREAM_CREATE_ERROR_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("APP_NAME", bean->GetStringValue("APP_NAME"));
        eventBean->Add("IS_PLAYBACK", bean->GetIntValue("IS_PLAYBACK"));
        eventBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
        eventBean->Add("ERROR_CODE", bean->GetIntValue("ERROR_CODE"));
        eventBean->Add("TIMES", INITIAL_VALUE);
        AddToEventVector(eventBean);
        MEDIA_LOG_I("MediaMonitorPolicy HandleCreateErrorToEventVector first num = %{public}d, APP_NAME = %{public}s", INITIAL_VALUE, eventBean->GetStringValue("APP_NAME").c_str());
    }
}

void MediaMonitorPolicy::HandleSilentPlaybackToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector");
    bool isInEventMap = false;
    auto isExist = [&bean](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == BACKGROUND_SILENT_PLAYBACK &&
            bean->GetStringValue("APP_NAME") == eventBean->GetStringValue("APP_NAME") &&
            bean->GetIntValue("APP_VERSION_CODE") == eventBean->GetIntValue("APP_VERSION_CODE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t num = (*it)->GetIntValue("TIMES");
        MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector before TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
        (*it)->UpdateIntMap("TIMES", ++num);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector after TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
    }
    MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::BACKGROUND_SILENT_PLAYBACK, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("APP_NAME", bean->GetStringValue("APP_NAME"));
        eventBean->Add("APP_VERSION_CODE", bean->GetIntValue("APP_VERSION_CODE"));
        eventBean->Add("TIMES", INITIAL_VALUE);
        AddToEventVector(eventBean);
        MEDIA_LOG_I("MediaMonitorPolicy HandleSilentPlaybackToEventVector first num = %{public}d, APP_NAME = %{public}s", INITIAL_VALUE, eventBean->GetStringValue("APP_NAME").c_str());
    }
}

void MediaMonitorPolicy::HandleUnderrunToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector");
    bool isInEventMap = false;
    auto isExist = [&bean](const std::shared_ptr<EventBean> &eventBean) {
        if (eventBean->GetEventId() == PERFORMANCE_UNDER_OVERRUN_STATS &&
            bean->GetStringValue("APP_NAME") == eventBean->GetStringValue("APP_NAME") &&
            bean->GetIntValue("IS_PLAYBACK") == eventBean->GetIntValue("IS_PLAYBACK") &&
            bean->GetIntValue("PIPE_TYPE") == eventBean->GetIntValue("PIPE_TYPE") &&
            bean->GetIntValue("STREAM_TYPE") == eventBean->GetIntValue("STREAM_TYPE")) {
            MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    auto it = std::find_if(eventVector_.begin(), eventVector_.end(), isExist);
    if (it != eventVector_.end()) {
        int32_t num = (*it)->GetIntValue("TIMES");
        MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector before TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
        (*it)->UpdateIntMap("TIMES", ++num);
        isInEventMap = true;
        MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector after TIMES = %{public}d, APP_NAME = %{public}s", num, (*it)->GetStringValue("APP_NAME").c_str());
    }
    MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector isInEventMap is %{public}d", isInEventMap);
    if (!isInEventMap) {
        std::shared_ptr<EventBean> eventBean = std::make_shared<EventBean>(ModuleId::AUDIO,
            EventId::PERFORMANCE_UNDER_OVERRUN_STATS, EventType::FREQUENCY_AGGREGATION_EVENT);
        eventBean->Add("APP_NAME", bean->GetStringValue("APP_NAME"));
        eventBean->Add("IS_PLAYBACK", bean->GetIntValue("IS_PLAYBACK"));
        eventBean->Add("PIPE_TYPE", bean->GetIntValue("PIPE_TYPE"));
        eventBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
        eventBean->Add("TIMES", INITIAL_VALUE);
        AddToEventVector(eventBean);
        MEDIA_LOG_I("MediaMonitorPolicy HandleUnderrunToEventVector first num = %{public}d, APP_NAME = %{public}s", INITIAL_VALUE, eventBean->GetStringValue("APP_NAME").c_str());
    }
}

void MediaMonitorPolicy::AddToEventVector(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_I("MediaMonitorPolicy AddToEventVector");
    eventVector_.push_back(bean);
}

void MediaMonitorPolicy::WhetherToHiSysEvent()
{
    MEDIA_LOG_I("MediaMonitorPolicy WhetherToHiSysEvent");
    if (eventVector_.size() > REQUIRE_WRITE_TIME) {
        ToHiSysEvent();
    }
}

void MediaMonitorPolicy::ToHiSysEvent()
{
    MEDIA_LOG_I("MediaMonitorPolicy ToHiSysEvent");
    std::lock_guard<std::mutex> lockEventVector(eventVectorMutex_);
    std::shared_ptr<EventBean> bean;
    for (auto &desc : eventVector_) {
        if (desc == nullptr) {
            continue;
        }
        WriteEvent(desc->GetEventId(), desc);
    }
    eventVector_.clear();
}

void MediaMonitorPolicy::WriteInfo(int32_t fd, std::string &dumpString)
{
    if (fd != -1) {
        int32_t remainderSize = REQUIRE_WRITE_TIME - eventVector_.size();
        int64_t elapsedTime = TimeUtils::GetCurSec() - curruntTime_;
        int64_t oneDay = 24 * 60 * 60;
        dumpString += "Counting of eventVector entries:";
        dumpString += "\n";
        dumpString += "    The current number of eventVector: " + std::to_string(eventVector_.size());
        dumpString += "\n";
        dumpString += "    Remaining number of starting refreshes: " + std::to_string(remainderSize);
        dumpString += "\n";
        dumpString += "\n";
        dumpString += "Time Count:";
        dumpString += "\n";
        dumpString += "    Time elapsed:" + std::to_string(elapsedTime) + "s";
        dumpString += "\n";
        dumpString += "    Remaining refresh time:" + std::to_string(oneDay - elapsedTime) + "s";
        dumpString += "\n";
        dumpString += "\n";
    }
}

} // namespace MediaMonitor
} // namespace Media
} // namespace OHOS