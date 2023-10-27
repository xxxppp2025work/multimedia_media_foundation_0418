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

#define HST_LOG_TAG "AudioSinkFilter"
#include "pipeline/filters/sink/audio_sink/audio_sink_filter.h"
#include "foundation/log.h"
#include "foundation/osal/utils/util.h"
#include "foundation/utils/dump_buffer.h"
#include "foundation/utils/steady_clock.h"
#include "pipeline/factory/filter_factory.h"
#include "pipeline/filters/common/plugin_settings.h"
#include "pipeline/filters/common/plugin_utils.h"
#include "plugin/common/plugin_attr_desc.h"
#include "plugin/common/plugin_time.h"
#include "plugin/common/plugin_types.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
using namespace Plugin;
namespace {
constexpr int REPORT_DURATION = 20 * HST_MSECOND; // 20 ms
constexpr int WAIT_PREROLLED_TIMEOUT = 80 * HST_MSECOND; // 80ms
}
static AutoRegisterFilter<AudioSinkFilter> g_registerFilterHelper("builtin.player.audiosink");

AudioSinkFilter::AudioSinkFilter(const std::string& name) : MediaSynchronousSink(name)
{
    filterType_ = FilterType::AUDIO_SINK;
    syncerPriority_ = IMediaSynchronizer::AUDIO_SINK;
    reportAnchorDuration_ = REPORT_DURATION;
    waitPrerolledTimeout_ = WAIT_PREROLLED_TIMEOUT;
    MEDIA_LOG_I("audio sink ctor called");
}
AudioSinkFilter::~AudioSinkFilter()
{
    MEDIA_LOG_D("audio sink dtor called");
    if (plugin_) {
        plugin_->Stop();
        plugin_->Deinit();
    }
}

void AudioSinkFilter::Init(EventReceiver* receiver, FilterCallback* callback)
{
    MediaSynchronousSink::Init(receiver, callback);
    outPorts_.clear();
}

Status AudioSinkFilter::SetPluginParameter(Tag tag, const Plugin::ValueType& value)
{
    return TranslatePluginStatus(plugin_->SetParameter(tag, value));
}

Status AudioSinkFilter::SetParameter(std::shared_ptr<Plugin::Meta>& meta)
{
    Tag tag = Tag::INVALID;
    if (!TranslateIntoParameter(key, tag)) {
        MEDIA_LOG_I("SetParameter key " PUBLIC_LOG_D32 " is out of boundary", key);
        return Status::ERROR_INVALID_PARAMETER_VALUE;
    }
    switch (tag) {
        case Tag::APP_PID:
            FALSE_RETURN_V_MSG_E(Any::IsSameTypeWith<int32_t>(value), Status::ERROR_INVALID_PARAMETER_TYPE,
                                 "APP_PID type should be int32_t");
            appPid_ = Plugin::AnyCast<int32_t>(value);
            break;
        case Tag::APP_UID:
            FALSE_RETURN_V_MSG_E(Any::IsSameTypeWith<int32_t>(value), Status::ERROR_INVALID_PARAMETER_TYPE,
                                 "APP_UID type should be int32_t");
            appUid_ = Plugin::AnyCast<int32_t>(value);
            break;
        case Tag::AUDIO_RENDER_INFO:
            FALSE_RETURN_V_MSG_E(Any::IsSameTypeWith<AudioRenderInfo>(value), Status::ERROR_INVALID_PARAMETER_TYPE,
                                 "AUDIO_RENDER_INFO type should be AudioRenderInfo");
            audioRenderInfo_ = Plugin::AnyCast<AudioRenderInfo>(value);
            break;
        case Tag::AUDIO_INTERRUPT_MODE:
            FALSE_RETURN_V_MSG_E(Any::IsSameTypeWith<int32_t>(value), Status::ERROR_INVALID_PARAMETER_TYPE,
                                 "AUDIO_INTERRUPT_MODE type should be int32_t");
            audioInterruptMode_ = static_cast<AudioInterruptMode>(Plugin::AnyCast<int32_t>(value));
            if (plugin_) {
                (void)plugin_->SetParameter(Tag::AUDIO_INTERRUPT_MODE, audioInterruptMode_);
            }
            break;
        default:
            break;
    }
    return Status::SUCCESS;
}

Status AudioSinkFilter::GetParameter(std::shared_ptr<Plugin::Meta>& meta) override;
{
    if (state_.load() == FilterState::CREATED) {
        return Status::ERROR_AGAIN;
    }
    Tag tag = Tag::INVALID;
    if (!TranslateIntoParameter(key, tag)) {
        MEDIA_LOG_I("GetParameter key " PUBLIC_LOG_D32 " is out of boundary", key);
        return Status::ERROR_INVALID_PARAMETER_VALUE;
    }
    RETURN_AGAIN_IF_NULL(plugin_);
    return TranslatePluginStatus(plugin_->GetParameter(tag, value));
}

std::shared_ptr<AVBufferQueueProducer> AudioSinkFilter::GetInputBufferQueue()
{
    if (state_ != FilterState::READY) {
        return Status::ERROR_INVALID_OPERATION;
    }
    return audioSink_->GetInputBufferQueue();
}

Status AudioSinkFilter::ConfigureToPreparePlugin(const std::shared_ptr<const Plugin::Meta>& meta)
{
    FAIL_RETURN_MSG(ConfigPluginWithMeta(*plugin_, *meta), "sink configuration failed.");
    FAIL_RETURN_MSG(TranslatePluginStatus(plugin_->Prepare()), "sink prepare failed");
    return Status::SUCCESS;
}

Status AudioSinkFilter::PushData(const std::string& inPort, const AVBufferPtr& buffer, int64_t offset)
{
    MEDIA_LOG_DD("audio sink push data started, state: " PUBLIC_LOG_D32, state_.load());
    if (isFlushing || state_.load() == FilterState::INITIALIZED) {
        MEDIA_LOG_DD("audio sink is flushing ignore this buffer");
        return Status::SUCCESS;
    }
    if (state_.load() != FilterState::RUNNING) {
        pushThreadIsBlocking = true;
        MEDIA_LOG_I("audio sink push data wait.");
        OSAL::ScopedLock lock(mutex_);
        startWorkingCondition_.Wait(lock, [this] {
            return state_ == FilterState::RUNNING || state_ == FilterState::INITIALIZED || isFlushing;
        });
        pushThreadIsBlocking = false;
    }
    if (isFlushing || state_.load() == FilterState::INITIALIZED) {
        MEDIA_LOG_I("PushData return due to: isFlushing = " PUBLIC_LOG_D32 ", state = " PUBLIC_LOG_D32,
                    isFlushing, static_cast<int>(state_.load()));
        return Status::SUCCESS;
    }
    DUMP_BUFFER2LOG("AudioSink Write", buffer, offset);
    FAIL_RETURN_MSG(WriteToPluginRefTimeSync(buffer), "audio sink write failed");
    if ((buffer->flag & BUFFER_FLAG_EOS) != 0) {
        plugin_->Drain();
        Event event{
            .srcFilter = name_,
            .type = EventType::EVENT_COMPLETE,
        };
        MEDIA_LOG_D("audio sink push data send event_complete");
        FilterBase::OnEvent(event);
    }
    MEDIA_LOG_DD("audio sink push data end");
    return Status::SUCCESS;
}

Status AudioSinkFilter::Start()
{
    MEDIA_LOG_I("start called");
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED) {
        MEDIA_LOG_W("sink is not ready when start, state: " PUBLIC_LOG_D32, static_cast<int32_t>(state_.load()));
        return Status::ERROR_INVALID_OPERATION;
    }
    forceUpdateTimeAnchorNextTime_ = true;
    auto err = FilterBase::Start();
    if (err != Status::SUCCESS) {
        MEDIA_LOG_E("audio sink filter start error");
        return err;
    }
    err = TranslatePluginStatus(plugin_->Start());
    FAIL_RETURN_MSG(err, "audio sink plugin start failed");
    if (pushThreadIsBlocking.load()) {
        startWorkingCondition_.NotifyOne();
    }
    frameCnt_ = 0;
    return Status::SUCCESS;
}

Status AudioSinkFilter::Stop()
{
    MEDIA_LOG_I("audio sink stop start");
    FilterBase::Stop();
    if (plugin_ != nullptr) {
        plugin_->Stop();
    }
    if (pushThreadIsBlocking.load()) {
        startWorkingCondition_.NotifyOne();
    }
    MEDIA_LOG_I("audio sink stop finish");
    return Status::SUCCESS;
}

Status AudioSinkFilter::Pause()
{
    MEDIA_LOG_I("audio sink filter pause start");
    // only worked when state is working
    if (state_ != FilterState::READY && state_ != FilterState::RUNNING) {
        MEDIA_LOG_W("audio sink cannot pause when not working");
        return Status::ERROR_INVALID_OPERATION;
    }
    auto err = FilterBase::Pause();
    FAIL_RETURN_MSG(err, "audio sink pause failed");
    err = TranslatePluginStatus(plugin_->Pause());
    MEDIA_LOG_D("audio sink filter pause end");
    return err;
}
Status AudioSinkFilter::Resume()
{
    MEDIA_LOG_I("audio sink filter resume");
    // only worked when state is paused
    if (state_ == FilterState::PAUSED) {
        forceUpdateTimeAnchorNextTime_ = true;
        state_ = FilterState::RUNNING;
        if (pushThreadIsBlocking) {
            startWorkingCondition_.NotifyOne();
        }
        if (frameCnt_ > 0) {
            frameCnt_ = 0;
        }
        return TranslatePluginStatus(plugin_->Resume());
    }
    return Status::SUCCESS;
}

void AudioSinkFilter::FlushStart()
{
    MEDIA_LOG_I("audio sink flush start entered");
    isFlushing = true;
    if (pushThreadIsBlocking) {
        startWorkingCondition_.NotifyOne();
    }
}

void AudioSinkFilter::FlushEnd()
{
    MEDIA_LOG_I("audio sink flush end entered");
    plugin_->Resume();
    isFlushing = false;
    ResetSyncInfo();
}
Status AudioSinkFilter::SetVolumeToPlugin()
{
    if (plugin_ == nullptr) {
        return Status::SUCCESS;
    }
    if (volume_ < 0) {
        MEDIA_LOG_D("No need to set volume because upper layer hasn't set it.");
        return Status::SUCCESS;
    }
    return TranslatePluginStatus(plugin_->SetVolume(volume_));
}
Status AudioSinkFilter::SetVolume(float volume)
{
    volume_ = volume;
    MEDIA_LOG_I("set volume " PUBLIC_LOG ".3f", volume);
    return SetVolumeToPlugin();
}

Status AudioSinkFilter::DoSyncWrite(const AVBufferPtr &buffer)
{
    bool render = true;
    if ((buffer->flag & BUFFER_FLAG_EOS) == 0) { // only need to update when not eos
        // audio sink always report time anchor and do not drop
        int64_t nowCt = 0;
        auto syncCenter = syncCenter_.lock();
        if (syncCenter) {
            nowCt = syncCenter->GetClockTimeNow();
        }
        if (lastReportedClockTime_ == HST_TIME_NONE || lastReportedClockTime_ + reportAnchorDuration_ <= nowCt ||
            forceUpdateTimeAnchorNextTime_) {
            uint64_t latency = 0;
            if (plugin_->GetLatency(latency) != Plugin::Status::OK) {
                MEDIA_LOG_W("failed to get latency");
            }
            if (syncCenter) {
                render = syncCenter->UpdateTimeAnchor(nowCt + latency, buffer->pts, this);
            }
            lastReportedClockTime_ = nowCt;
            forceUpdateTimeAnchorNextTime_ = true;
        }
        latestBufferPts_ = buffer->pts;
        latestBufferDuration_ = buffer->duration;
    }
    if (!render) {
        MEDIA_LOG_DD("drop buffer with pts " PUBLIC_LOG_D64 " due to seek not need to render", buffer->pts);
        return Status::SUCCESS;
    } else {
        return TranslatePluginStatus(plugin_->Write(buffer));
    }
}

void AudioSinkFilter::ResetSyncInfo()
{
    ResetPrerollReported();
    lastReportedClockTime_ = HST_TIME_NONE;
    latestBufferPts_ = HST_TIME_NONE;
    latestBufferDuration_ = HST_TIME_NONE;
}

void AudioSinkFilter::OnEvent(const Plugin::PluginEvent& event)
{
    FilterBase::OnEvent(Event{name_, EventType::EVENT_PLUGIN_EVENT, event});
}
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
