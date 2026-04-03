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
#define HST_LOG_TAG "Task"

#include "foundation/osal/thread/task.h"
#include "foundation/cpp_ext/memory_ext.h"
#include "foundation/log.h"
#include <thread>
#include <mutex>
#include <condition_variable>

namespace OHOS {
namespace Media {
namespace OSAL {
Task::Task(std::string name, ThreadPriority priority)
    : name_(std::move(name)), priority_(priority), runningState_(RunningState::STOPPED)
{
    MEDIA_LOG_D("task " PUBLIC_LOG_S " ctor called", name_.c_str());
    loop_ = CppExt::make_unique<OSAL::Thread>(priority);
    loop_->SetName(name_);
}

Task::Task(std::string name, std::function<void()> handler, ThreadPriority priority)
    : Task(std::move(name), priority)
{
    MEDIA_LOG_D("task " PUBLIC_LOG_S " ctor called", name_.c_str());
    handler_ = std::move(handler);
}

Task::~Task()
{
    MEDIA_LOG_I("task " PUBLIC_LOG_S " dtor called", name_.c_str());
    runningState_ = RunningState::STOPPED;
    syncCond_.NotifyAll();
}

void Task::Start()
{
#ifndef START_FAKE_TASK
    MEDIA_LOG_I("task " PUBLIC_LOG_S " start called", name_.c_str());
    OSAL::ScopedLock lock(stateMutex_);
    runningState_ = RunningState::STARTED;
    if (!loop_) { // thread not exist
        loop_ = CppExt::make_unique<OSAL::Thread>(priority_);
    }
    if (!loop_->HasThread() && !loop_->CreateThread([this] { Run(); })) {
        MEDIA_LOG_E("task " PUBLIC_LOG_S " create failed", name_.c_str());
    } else {
        syncCond_.NotifyAll();
    }
#endif
}

void Task::Stop()
{
    MEDIA_LOG_W("task " PUBLIC_LOG_S " stop entered, current state: " PUBLIC_LOG_D32,
                name_.c_str(), runningState_.load());
    OSAL::ScopedLock lock(stateMutex_);
    if (runningState_.load() != RunningState::STOPPED) {
        runningState_ = RunningState::STOPPING;
        syncCond_.NotifyAll();
        syncCond_.Wait(lock, [this] { return runningState_.load() == RunningState::STOPPED; });
        if (loop_ && loop_->HasThread()) {
            loop_ = nullptr;
        }
    }
    MEDIA_LOG_W("task " PUBLIC_LOG_S " stop exited", name_.c_str());
}

void Task::StopAsync()
{
    MEDIA_LOG_D("task " PUBLIC_LOG_S " StopAsync called", name_.c_str());
    OSAL::ScopedLock lock(stateMutex_);
    if (runningState_.load() != RunningState::STOPPED) {
        runningState_ = RunningState::STOPPING;
    }
}

void Task::Pause()
{
    OSAL::ScopedLock lock(stateMutex_);
    RunningState state = runningState_.load();
    MEDIA_LOG_I("task " PUBLIC_LOG_S " Pause called, running state = " PUBLIC_LOG_D32, name_.c_str(), state);
    switch (state) {
        case RunningState::STARTED: {
            runningState_ = RunningState::PAUSING;
            syncCond_.Wait(lock, [this] {
                return runningState_.load() == RunningState::PAUSED || runningState_.load() == RunningState::STOPPED;
            });
            break;
        }
        case RunningState::STOPPING: {
            syncCond_.Wait(lock, [this] { return runningState_.load() == RunningState::STOPPED; });
            break;
        }
        case RunningState::PAUSING: {
            syncCond_.Wait(lock, [this] { return runningState_.load() == RunningState::PAUSED; });
            break;
        }
        default:
            break;
    }
    MEDIA_LOG_I("task " PUBLIC_LOG_S " Pause done.", name_.c_str());
}

void Task::PauseAsync()
{
    MEDIA_LOG_I("task " PUBLIC_LOG_S " PauseAsync called", name_.c_str());
    OSAL::ScopedLock lock(stateMutex_);
    if (runningState_.load() == RunningState::STARTED) {
        runningState_ = RunningState::PAUSING;
    }
}

void Task::PauseWithTimeout(int64_t timeoutMs)
{
    MEDIA_LOG_I("task " PUBLIC_LOG_S " PauseWithTimeout with timeout " PUBLIC_LOG_D64 " ms", name_.c_str(), timeoutMs);
    
    std::atomic<bool> timeoutTriggered{false};
    std::mutex timerMutex;
    std::condition_variable timerCond;
    std::atomic<bool> timerRunning{true};
    
    auto timerThread = std::thread([&]() {
        std::unique_lock<std::mutex> lock(timerMutex);
        auto waitResult = timerCond.wait_for(lock, std::chrono::milliseconds(timeoutMs), [&]() {
            return !timerRunning.load();
        });
        
        if (!waitResult && timerRunning.load()) {
            timeoutTriggered.store(true);
            MEDIA_LOG_W("task " PUBLIC_LOG_S " Pause timeout triggered", name_.c_str());
        }
    });
    
    Pause();
    
    {
        std::lock_guard<std::mutex> lock(timerMutex);
        timerRunning.store(false);
        timerCond.notify_all();
    }
    
    if (timerThread.joinable()) {
        timerThread.join();
    }
    
    if (timeoutTriggered.load()) {
        MEDIA_LOG_W("task " PUBLIC_LOG_S " Pause timeout triggered, force stopping task", name_.c_str());
        Stop();
    }
}

void Task::RegisterHandler(std::function<void()> handler)
{
    MEDIA_LOG_D("task " PUBLIC_LOG_S " RegisterHandler called", name_.c_str());
    handler_ = std::move(handler);
}

void Task::DoTask()
{
    MEDIA_LOG_D("task " PUBLIC_LOG_S " not override DoTask...", name_.c_str());
}

void Task::Run()
{
    for (;;) {
        MEDIA_LOG_DD("task " PUBLIC_LOG_S " is running on state : " PUBLIC_LOG_D32,
                     name_.c_str(), runningState_.load());
        if (runningState_.load() == RunningState::STARTED) {
            handler_();
        }
        OSAL::ScopedLock lock(stateMutex_);
        if (runningState_.load() == RunningState::PAUSING || runningState_.load() == RunningState::PAUSED) {
            runningState_ = RunningState::PAUSED;
            syncCond_.NotifyAll();
            constexpr int timeoutMs = 500;
            syncCond_.WaitFor(lock, timeoutMs, [this] { return runningState_.load() != RunningState::PAUSED; });
        }
        if (runningState_.load() == RunningState::STOPPING || runningState_.load() == RunningState::STOPPED) {
            MEDIA_LOG_I("task " PUBLIC_LOG_S " is stopped", name_.c_str());
            runningState_ = RunningState::STOPPED;
            syncCond_.NotifyAll();
            break;
        }
    }
}
} // namespace OSAL
} // namespace Media
} // namespace OHOS
