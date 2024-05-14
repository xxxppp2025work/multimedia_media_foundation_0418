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

#include "event_aggregate.h"
#include "log.h"
#include "media_monitor_info.h"
#include "monitor_utils.h"
#include "audio_system_manager.h"
#include "audio_device_info.h"

using OHOS::AudioStandard::AudioSystemManager;

namespace OHOS {
namespace Media {
namespace MediaMonitor {

static constexpr int NEED_INCREASE_FREQUENCY = 30;
static constexpr int UNINITIALIZED = -1;

EventAggregate::EventAggregate()
    :audioMemo_(AudioMemo::GetAudioMemo()),
    mediaMonitorPolicy_(MediaMonitorPolicy::GetMediaMonitorPolicy())
{
    MEDIA_LOG_D("EventAggregate::EventAggregate");
}

EventAggregate::~EventAggregate()
{
    MEDIA_LOG_D("EventAggregate::~EventAggregate");
}

void EventAggregate::WriteEvent(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate WriteEvent");
    if (bean == nullptr) {
        MEDIA_LOG_E("eventBean is nullptr");
        return;
    }

    EventId eventId = bean->GetEventId();
    switch (eventId) {
        case HEADSET_CHANGE:
            mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);
            break;
        case AUDIO_ROUTE_CHANGE:
            mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);
            break;
        default:
            UpdateAggregateEventList(bean);
            break;
    }
}

void EventAggregate::UpdateAggregateEventList(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate UpdateAggregateEventList");
    EventId eventId = bean->GetEventId();
    switch (eventId) {
        case DEVICE_CHANGE:
            HandleDeviceChangeEvent(bean);
            break;
        case STREAM_CHANGE:
            HandleStreamChangeEvent(bean);
            break;
        case AUDIO_STREAM_EXHAUSTED_STATS:
            HandleStreamExhaustedErrorEvent(bean);
            break;
        case AUDIO_STREAM_CREATE_ERROR_STATS:
            HandleStreamCreateErrorEvent(bean);
            break;
        case BACKGROUND_SILENT_PLAYBACK:
            HandleBackgroundSilentPlayback(bean);
            break;
        case PERFORMANCE_UNDER_OVERRUN_STATS:
            HandleUnderrunStatistic(bean);
            break;
        case SET_FORCE_USE_AUDIO_DEVICE:
            HandleForceUseDevice(bean);
            break;
        case CAPTURE_MUTE_STATUS_CHANGE:
            HandleCaptureMutedStatusChange(bean);
            break;
        case VOLUME_CHANGE:
            HandleVolumeChange(bean);
        default:
            break;
    }
}

void EventAggregate::HandleDeviceChangeEvent(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleDeviceChangeEvent");
    HandleDeviceChangeForDeviceUsage(bean);
    HandleDeviceChangeForCaptureMuted(bean);
    HandleDeviceChangeForVolume(bean);
    mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);
}

void EventAggregate::HandleDeviceChangeForDeviceUsage(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleDeviceChangeForDeviceUsage");
    auto isExist = [&bean](const std::shared_ptr<EventBean> &deviceUsageBean) {
        if (bean->GetIntValue("ISOUTPUT") == deviceUsageBean->GetIntValue("IS_PLAYBACK") &&
            bean->GetIntValue("STREAMID") == deviceUsageBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAMTYPE") == deviceUsageBean->GetIntValue("STREAM_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForDeviceUsage lamda return true");
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForDeviceUsage bean DEVICETYPE %{public}d, deviceUsageBean DEVICE_TYPE %{public}d", bean->GetIntValue("DEVICETYPE"), deviceUsageBean->GetIntValue("DEVICE_TYPE"));
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockDeviceUsageMap(deviceUsageMutex_);
    auto it = std::find_if(deviceUsageVector_.begin(), deviceUsageVector_.end(), isExist);
    if (it != deviceUsageVector_.end() &&
        bean->GetIntValue("DEVICETYPE") != (*it)->GetIntValue("DEVICE_TYPE")) {
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandDeviceUsageToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForDeviceUsage before update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
        (*it)->UpdateIntMap("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
        (*it)->UpdateUint64Map("START_TIME", TimeUtils::GetCurSec());
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForDeviceUsage after update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
    }
}

void EventAggregate::HandleDeviceChangeForCaptureMuted(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted");
    if (bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("HandleDeviceChangeForCaptureMuted is playback");
        return;
    }
    if (!bean->GetIntValue("MUTED")) {
        MEDIA_LOG_D("HandleDeviceChangeForCaptureMuted is not muted");
        return;
    }
    auto isExist = [&bean](const std::shared_ptr<EventBean> &captureMutedBean) {
        if (bean->GetIntValue("STREAMID") == captureMutedBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAM_TYPE") == captureMutedBean->GetIntValue("STREAM_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted lamda return true");
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted bean DEVICE_TYPE %{public}d, captureMutedBean DEVICE_TYPE %{public}d", bean->GetIntValue("DEVICETYPE"), captureMutedBean->GetIntValue("DEVICE_TYPE"));
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockCaptureMutedMap(captureMutedMutex_);
    auto it = std::find_if(captureMutedVector_.begin(), captureMutedVector_.end(), isExist);
    if (it != captureMutedVector_.end() &&
        bean->GetIntValue("DEVICE_TYPE") != (*it)->GetIntValue("DEVICE_TYPE")) {
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandleCaptureMutedToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted before update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
        (*it)->UpdateIntMap("DEVICE_TYPE", bean->GetIntValue("DEVICE_TYPE"));
        (*it)->UpdateUint64Map("START_TIME", TimeUtils::GetCurSec());
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted after update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
    }
}

void EventAggregate::HandleDeviceChangeForVolume(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleDeviceChangeForVolume");
    if (!bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("HandleDeviceChangeForVolume is not playback");
        return;
    }
    auto isExist = [&bean](const std::shared_ptr<EventBean> &volumeBean) {
        if (bean->GetIntValue("STREAMID") == volumeBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAMTYPE") == volumeBean->GetIntValue("STREAM_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted lamda return true");
            MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted bean DEVICE_TYPE %{public}d, captureMutedBean DEVICE_TYPE %{public}d", bean->GetIntValue("DEVICETYPE"), volumeBean->GetIntValue("DEVICE_TYPE"));
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> volumeMutedMap(volumeMutex_);
    auto it = std::find_if(volumeVector_.begin(), volumeVector_.end(), isExist);
    if (it != volumeVector_.end() &&
        bean->GetIntValue("DEVICETYPE") != (*it)->GetIntValue("DEVICE_TYPE")) {
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandleVolumeToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted before update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
        (*it)->UpdateIntMap("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
        (*it)->UpdateUint64Map("START_TIME", TimeUtils::GetCurSec());
        MEDIA_LOG_D("EventAggregate HandleDeviceChangeForCaptureMuted after update DEVICETYPE %{public}d, START_TIME %{public}llu", bean->GetIntValue("DEVICETYPE"), (*it)->GetUint64Value("START_TIME"));
    }
}

void EventAggregate::HandleStreamChangeEvent(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleStreamChangeEvent");
    if (bean->GetIntValue("STATE") == AudioStandard::State::RUNNING) {
        uint64_t curruntTime = TimeUtils::GetCurSec();
        AddToDeviceUsage(bean, curruntTime);
        AddToStreamUsage(bean, curruntTime);
        AddToCaptureMuteUsage(bean, curruntTime);
        AddToVolumeVector(bean, curruntTime);
    } else if (bean->GetIntValue("STATE") == AudioStandard::State::STOPPED ||
                bean->GetIntValue("STATE") == AudioStandard::State::PAUSED) {
        MEDIA_LOG_D("EventAggregate HandleStreamChangeEvent State::STOPPED/PAUSED");
        HandleDeviceUsage(bean);
        HandleStreamUsage(bean);
        HandleCaptureMuted(bean);
        HandleStreamChangeForVolume(bean);
    }
    mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);
}

void EventAggregate::AddToDeviceUsage(std::shared_ptr<EventBean> &bean, uint64_t curruntTime)
{
    MEDIA_LOG_D("EventAggregate AddToDeviceUsage");
    std::lock_guard<std::mutex> lockDeviceUsageMap(deviceUsageMutex_);
    int32_t deviceType = bean->GetIntValue("DEVICETYPE");
    std::shared_ptr<EventBean> deviceUsageBean = std::make_shared<EventBean>();
    MEDIA_LOG_D("EventAggregate HandleStreamChangeEvent State::RUNNING, curruntTime %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", curruntTime, NEED_INCREASE_FREQUENCY);
    deviceUsageBean->Add("IS_PLAYBACK", bean->GetIntValue("ISOUTPUT"));
    deviceUsageBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
    deviceUsageBean->Add("UID", bean->GetIntValue("UID"));
    deviceUsageBean->Add("PID", bean->GetIntValue("PID"));
    deviceUsageBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
    deviceUsageBean->Add("STATE", bean->GetIntValue("STATE"));
    deviceUsageBean->Add("DEVICE_TYPE", deviceType);
    deviceUsageBean->Add("START_TIME", curruntTime);
    deviceUsageVector_.push_back(deviceUsageBean);
    if (deviceType == AudioStandard::DEVICE_TYPE_BLUETOOTH_SCO ||
        deviceType == AudioStandard::DEVICE_TYPE_BLUETOOTH_A2DP) {
        deviceUsageBean->Add("BT_TYPE", bean->GetIntValue("BT_TYPE"));
    }
}

void EventAggregate::AddToStreamUsage(std::shared_ptr<EventBean> &bean, uint64_t curruntTime)
{
    MEDIA_LOG_D("EventAggregate AddToStreamUsage");
    std::lock_guard<std::mutex> lockStreamUsageMap(streamUsageMutex_);
    std::shared_ptr<EventBean> streamUsageBean = std::make_shared<EventBean>();
    MEDIA_LOG_D("EventAggregate AddToStreamUsage State::RUNNING, curruntTime %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", curruntTime, NEED_INCREASE_FREQUENCY);
    streamUsageBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
    streamUsageBean->Add("UID", bean->GetIntValue("UID"));
    streamUsageBean->Add("PID", bean->GetIntValue("PID"));
    streamUsageBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
    streamUsageBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
    MEDIA_LOG_D("EventAggregate AddToStreamUsage DEVICE_TYPE: %{public}d, DEVICETYPE: %{public}d", 
        streamUsageBean->GetIntValue("DEVICE_TYPE"), bean->GetIntValue("DEVICETYPE"));
    streamUsageBean->Add("IS_PLAYBACK", bean->GetIntValue("ISOUTPUT"));
    streamUsageBean->Add("PIPE_TYPE", bean->GetIntValue("PIPE_TYPE"));
    streamUsageBean->Add("APP_NAME", bean->GetStringValue("APP_NAME"));
    streamUsageBean->Add("STATE", bean->GetIntValue("STATE"));
    streamUsageBean->Add("START_TIME", curruntTime);
    streamUsageVector_.push_back(streamUsageBean);
}

void EventAggregate::AddToCaptureMuteUsage(std::shared_ptr<EventBean> &bean, uint64_t curruntTime)
{
    MEDIA_LOG_D("EventAggregate AddToStreamUsage");
    if (bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("AddToCaptureMuteUsage is playback");
        return;
    }
    if (!bean->GetIntValue("MUTED")) {
        MEDIA_LOG_D("AddToCaptureMuteUsage is not muted");
        return;
    }
    std::lock_guard<std::mutex> lockCaptureMutedMap(captureMutedMutex_);
    std::shared_ptr<EventBean> captureMutedBean = std::make_shared<EventBean>();
    captureMutedBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
    captureMutedBean->Add("STREAM_TYPE", bean->GetIntValue("STREAM_TYPE"));
    captureMutedBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
    captureMutedBean->Add("START_TIME", curruntTime);
    captureMutedVector_.push_back(captureMutedBean);
}

void EventAggregate::AddToVolumeVector(std::shared_ptr<EventBean> &bean, uint64_t curruntTime)
{
    MEDIA_LOG_D("EventAggregate AddToVolumeVector");
    if (!bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("EventAggregate AddToVolumeVector is not playback");
        return;
    }
    auto isExist = [&bean](const std::shared_ptr<EventBean> &volumeBean) {
        if (bean->GetIntValue("STREAMID") == volumeBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAMTYPE") == volumeBean->GetIntValue("STREAM_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleVolumeChange lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> volumeMutedMap(volumeMutex_);
    bool isInVolumeMap = false;
    auto it = std::find_if(volumeVector_.begin(), volumeVector_.end(), isExist);
    if (it != volumeVector_.end()) {
        MEDIA_LOG_D("EventAggregate HandleVolumeChange it != volumeVector_.end()");
        uint64_t curruntTime = TimeUtils::GetCurSec();
        if ((*it)->GetIntValue("DEVICE_TYPE") == UNINITIALIZED) {
            (*it)->UpdateIntMap("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
        } else {
            (*it)->Add("DEVICE_TYPE",  bean->GetIntValue("DEVICETYPE"));
        }
        (*it)->Add("START_TIME", curruntTime);
        isInVolumeMap = true;
    }
    if (!isInVolumeMap) {
        std::shared_ptr<EventBean> volumeBean = std::make_shared<EventBean>();
        volumeBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
        volumeBean->Add("STREAM_TYPE", bean->GetIntValue("STREAMTYPE"));
        volumeBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
        volumeBean->Add("LEVEL", UNINITIALIZED);
        volumeBean->Add("START_TIME", curruntTime);
        volumeVector_.push_back(volumeBean);
    }
}

void EventAggregate::HandleDeviceUsage(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandDeviceUsage");
    auto isExist = [&bean](const std::shared_ptr<EventBean> &deviceUsageBean) {
        if (bean->GetIntValue("STREAMID") == deviceUsageBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("UID") == deviceUsageBean->GetIntValue("UID") &&
            bean->GetIntValue("PID") == deviceUsageBean->GetIntValue("PID") &&
            bean->GetIntValue("STREAM_TYPE") == deviceUsageBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("DEVICETYPE") == deviceUsageBean->GetIntValue("DEVICE_TYPE") &&
            bean->GetIntValue("ISOUTPUT") == deviceUsageBean->GetIntValue("IS_PLAYBACK")) {
            MEDIA_LOG_D("EventAggregate HandDeviceUsage lamda return true");
            return true;
        }
        return false;
    };
    std::lock_guard<std::mutex> lockDeviceUsageMap(deviceUsageMutex_);
    auto it = std::find_if(deviceUsageVector_.begin(), deviceUsageVector_.end(), isExist);
    if (it != deviceUsageVector_.end()) {
        MEDIA_LOG_D("EventAggregate HandDeviceUsage it != deviceUsageVector_.end()");
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        int32_t deviceType = (*it)->GetIntValue("DEVICE_TYPE");
        MEDIA_LOG_D("EventAggregate HandDeviceUsage duration %{public}lld, START_TIME %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", duration, (*it)->GetUint64Value("START_TIME"), NEED_INCREASE_FREQUENCY);
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandDeviceUsageToEventVector(*it);
            if (deviceType == AudioStandard::DEVICE_TYPE_BLUETOOTH_SCO ||
                deviceType == AudioStandard::DEVICE_TYPE_BLUETOOTH_A2DP) {
                mediaMonitorPolicy_.HandBtUsageToEventVector(*it);
            }
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandDeviceUsage deviceUsageVector_ before erase deviceUsageVector_.size() %{public}d", deviceUsageVector_.size());
        deviceUsageVector_.erase(it);
        MEDIA_LOG_D("EventAggregate HandDeviceUsage deviceUsageVector_ after erase deviceUsageVector_.size() %{public}d", deviceUsageVector_.size());
    }
}

void EventAggregate::HandleStreamUsage(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleStreamUsage");
    auto isExist = [&bean](const std::shared_ptr<EventBean> &streamUsageBean) {
        if (bean->GetIntValue("STREAMID") == streamUsageBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("UID") == streamUsageBean->GetIntValue("UID") &&
            bean->GetIntValue("PID") == streamUsageBean->GetIntValue("PID") &&
            bean->GetIntValue("STREAM_TYPE") == streamUsageBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("DEVICETYPE") == streamUsageBean->GetIntValue("DEVICE_TYPE") &&
            bean->GetIntValue("ISOUTPUT") == streamUsageBean->GetIntValue("IS_PLAYBACK") &&
            bean->GetIntValue("PIPE_TYPE") == streamUsageBean->GetIntValue("PIPE_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleStreamUsage lamda return true");
            return true;
        } else {
            MEDIA_LOG_D("HandleStreamUsage streamUsageBean \
                [STREAMID:%{public}d, UID:%{public}d, PID:%{public}d, STREAM_TYPE:%{public}d, DEVICETYPE:%{public}d, IS_PLAYBACK:%{public}d, PIPE_TYPE:%{public}d]",
                streamUsageBean->GetIntValue("STREAMID"), streamUsageBean->GetIntValue("UID"),
                streamUsageBean->GetIntValue("PID"), streamUsageBean->GetIntValue("STREAM_TYPE"),
                streamUsageBean->GetIntValue("DEVICE_TYPE"), streamUsageBean->GetIntValue("IS_PLAYBACK"),
                streamUsageBean->GetIntValue("PIPE_TYPE"));
        }
        return false;
    };
    MEDIA_LOG_D("HandleStreamUsage bean \
        [STREAMID:%{public}d, UID:%{public}d, PID:%{public}d, STREAM_TYPE:%{public}d, DEVICETYPE:%{public}d, IS_PLAYBACK:%{public}d, PIPE_TYPE:%{public}d]",
        bean->GetIntValue("STREAMID"), bean->GetIntValue("UID"), bean->GetIntValue("PID"), bean->GetIntValue("STREAM_TYPE"),
        bean->GetIntValue("DEVICETYPE"), bean->GetIntValue("ISOUTPUT"), bean->GetIntValue("PIPE_TYPE"));

    std::lock_guard<std::mutex> lockStreamUsageMap(streamUsageMutex_);
    auto it = std::find_if(streamUsageVector_.begin(), streamUsageVector_.end(), isExist);
    if (it != streamUsageVector_.end()) {
        MEDIA_LOG_D("EventAggregate HandDeviceUsage it != streamUsageVector_.end()");
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        MEDIA_LOG_D("EventAggregate HandleStreamUsage duration %{public}lld, START_TIME %{public}llu, NEED_INCREASE_FREQUENCY %{public}d",
            duration, (*it)->GetUint64Value("START_TIME"), NEED_INCREASE_FREQUENCY);
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandStreamUsageToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleStreamUsage streamUsageVector_ before erase streamUsageVector_.size() %{public}d", streamUsageVector_.size());
        streamUsageVector_.erase(it);
        MEDIA_LOG_D("EventAggregate HandleStreamUsage streamUsageVector_ after erase streamUsageVector_.size() %{public}d", streamUsageVector_.size());
    }
}

void EventAggregate::HandleCaptureMuted(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleCaptureMuted");
    if (bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("HandleCaptureMuted is playback");
        return;
    }
    auto isExist = [&bean](const std::shared_ptr<EventBean> &captureMutedBean) {
        if (bean->GetIntValue("STREAMID") == captureMutedBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAM_TYPE") == captureMutedBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("DEVICETYPE") == captureMutedBean->GetIntValue("DEVICE_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleCaptureMuted lamda return true");
            return true;
        }
        return false;
    };

    MEDIA_LOG_D("HandleCaptureMuted bean [STREAMID:%{public}d, STREAM_TYPE:%{public}d, DEVICETYPE:%{public}d]",
        bean->GetIntValue("STREAMID"), bean->GetIntValue("STREAM_TYPE"), bean->GetIntValue("DEVICETYPE"));

    std::lock_guard<std::mutex> lockCaptureMutedMap(captureMutedMutex_);
    auto it = std::find_if(captureMutedVector_.begin(), captureMutedVector_.end(), isExist);
    if (it != captureMutedVector_.end()) {
        MEDIA_LOG_D("EventAggregate HandleCaptureMuted it != captureMutedVector_.end()");
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        MEDIA_LOG_D("EventAggregate HandleCaptureMuted duration %{public}lld, START_TIME %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", duration, (*it)->GetUint64Value("START_TIME"), NEED_INCREASE_FREQUENCY);
        if ((*it)->GetIntValue("MUTED") && duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            mediaMonitorPolicy_.HandleCaptureMutedToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleCaptureMuted captureMutedVector_ before erase captureMutedVector_.size() %{public}d", captureMutedVector_.size());
        captureMutedVector_.erase(it);
        MEDIA_LOG_D("EventAggregate HandleCaptureMuted captureMutedVector_ after erase captureMutedVector_.size() %{public}d", captureMutedVector_.size());
    }

}

void EventAggregate::HandleStreamChangeForVolume(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume");
    auto isExist = [&bean](const std::shared_ptr<EventBean> &volumeBean) {
        if (bean->GetIntValue("ISOUTPUT") &&
            bean->GetIntValue("STREAMID") == volumeBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAMTYPE") == volumeBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("DEVICETYPE") == volumeBean->GetIntValue("DEVICE_TYPE")) {
            MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume lamda return true");
            return true;
        }
        return false;
    };

    std::lock_guard<std::mutex> volumeMutedMap(volumeMutex_);
    auto it = std::find_if(volumeVector_.begin(), volumeVector_.end(), isExist);
    if (it != volumeVector_.end()) {
        MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume it != volumeVector_.end()");
        int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
        MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume duration %{public}lld, START_TIME %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", duration, (*it)->GetUint64Value("START_TIME"), NEED_INCREASE_FREQUENCY);
        if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
            (*it)->Add("DURATION", static_cast<uint64_t>(duration));
            MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume duration %{public}llu to eventVector", (*it)->GetUint64Value("DURATION"));
            mediaMonitorPolicy_.HandleVolumeToEventVector(*it);
            mediaMonitorPolicy_.WhetherToHiSysEvent();
        }
        MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume volumeVector_ before erase volumeVector_.size() %{public}d", captureMutedVector_.size());
        volumeVector_.erase(it);
        MEDIA_LOG_D("EventAggregate HandleStreamChangeForVolume volumeVector_ after erase volumeVector_.size() %{public}d", captureMutedVector_.size());
    }
}

void EventAggregate::HandleCaptureMutedStatusChange(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleCaptureMutedStatusChange");
    if (!bean->GetIntValue("MUTED")) {
        HandleCaptureMuted(bean);
    } else {
        uint64_t curruntTime = TimeUtils::GetCurSec();
        AddToCaptureMuteUsage(bean, curruntTime);
    }
}

void EventAggregate::HandleVolumeChange(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleVolumeChange");
    mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);

    if (!bean->GetIntValue("ISOUTPUT")) {
        MEDIA_LOG_D("EventAggregate HandleVolumeChange is not playback");
        return;
    }
    auto isExist = [&bean](const std::shared_ptr<EventBean> &volumeBean) {
        if (bean->GetIntValue("STREAMID") == volumeBean->GetIntValue("STREAMID") &&
            bean->GetIntValue("STREAMTYPE") == volumeBean->GetIntValue("STREAM_TYPE") &&
            bean->GetIntValue("SYSVOLUME") != volumeBean->GetIntValue("LEVEL")) {
            MEDIA_LOG_D("EventAggregate HandleVolumeChange lamda return true");
            return true;
        }
        return false;
    };
    bool isInVolumeMap = false;
    std::lock_guard<std::mutex> volumeMutedMap(volumeMutex_);
    auto it = std::find_if(volumeVector_.begin(), volumeVector_.end(), isExist);
    if (it != volumeVector_.end()) {
        if ((*it)->GetIntValue("LEVEL") == UNINITIALIZED) {
            (*it)->UpdateIntMap("LEVEL", bean->GetIntValue("SYSVOLUME"));
        } else {
            (*it)->Add("LEVEL",  bean->GetIntValue("SYSVOLUME"));
        }
        if ((*it)->GetUint64Value("START_TIME") >= 0) {
            MEDIA_LOG_D("EventAggregate HandleVolumeChange it != volumeVector_.end()");
            int64_t duration = TimeUtils::GetCurSec() - (*it)->GetUint64Value("START_TIME");
            MEDIA_LOG_D("EventAggregate HandleVolumeChange duration %{public}lld, START_TIME %{public}llu, NEED_INCREASE_FREQUENCY %{public}d", duration, (*it)->GetUint64Value("START_TIME"), NEED_INCREASE_FREQUENCY);
            if (duration > 0 && duration > NEED_INCREASE_FREQUENCY) {
                (*it)->Add("DURATION", static_cast<uint64_t>(duration));
                mediaMonitorPolicy_.HandleVolumeToEventVector(*it);
                mediaMonitorPolicy_.WhetherToHiSysEvent();
            }
        }
        isInVolumeMap = true;
    }
    if (!isInVolumeMap) {
        std::shared_ptr<EventBean> volumeBean = std::make_shared<EventBean>();
        volumeBean->Add("STREAMID", bean->GetIntValue("STREAMID"));
        volumeBean->Add("STREAM_TYPE", bean->GetIntValue("STREAMTYPE"));
        volumeBean->Add("DEVICE_TYPE", bean->GetIntValue("DEVICETYPE"));
        volumeBean->Add("LEVEL", bean->GetIntValue("SYSVOLUME"));
        volumeVector_.push_back(volumeBean);
    }
}

void EventAggregate::HandleStreamExhaustedErrorEvent(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleStreamExhaustedErrorEvent");
    mediaMonitorPolicy_.HandleExhaustedToEventVector(bean->GetStringValue("DUBIOUS_APP"));
    mediaMonitorPolicy_.WhetherToHiSysEvent();
}

void EventAggregate::HandleStreamCreateErrorEvent(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleStreamCreateErrorEvent");
    mediaMonitorPolicy_.HandleCreateErrorToEventVector(bean);
    mediaMonitorPolicy_.WhetherToHiSysEvent();
}

void EventAggregate::HandleBackgroundSilentPlayback(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleBackgroundSilentPlayback");
    mediaMonitorPolicy_.HandleSilentPlaybackToEventVector(bean);
    mediaMonitorPolicy_.WhetherToHiSysEvent();
}

void EventAggregate::HandleUnderrunStatistic(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleUnderrunStatistic");
    mediaMonitorPolicy_.HandleUnderrunToEventVector(bean);
    mediaMonitorPolicy_.WhetherToHiSysEvent();
}

void EventAggregate::HandleForceUseDevice(std::shared_ptr<EventBean> &bean)
{
    MEDIA_LOG_D("EventAggregate HandleForceUseDevice");
    audioMemo_.UpdataRouteInfo(bean);
    mediaMonitorPolicy_.WriteEvent(bean->GetEventId(), bean);
}

void EventAggregate::WriteInfo(int32_t fd, std::string &dumpString)
{
    if (fd != -1) {
        mediaMonitorPolicy_.WriteInfo(fd, dumpString);
    }
}

} // namespace MediaMonitor
} // namespace Media
} // namespace OHOS