/*
 * Copyright (C) 2025 Huawei Device Co., Ltd.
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

#ifndef MEDIA_TIMEOUT_CHECKER_H
#define MEDIA_TIMEOUT_CHECKER_H

#include <iostream>
#include <queue>
#include <functional>
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <unordered_map>
#include <atomic>
#include <map>

struct Task {
    int id;
    std::chrono::steady_clock::time_point timeout;
    std::function<void(void*)> callback;
    void *args;

    bool operator<(const Task& other) const
    {
        return timeout > other.timeout;
    }
};

class TimeoutChecker {
private:
    std::priority_queue<Task> taskQueue;
    std::unordered_map<int, Task> taskMap;
    std::mutex mtx;
    std::condition_variable cv;
    std::atomic<bool> running{true};
    std::thread workerThread;

public:
    TimeoutChecker()
    {
        workerThread = std::thread(&TimeoutChecker::worker, this);
    }

    ~TimeoutChecker()
    {
        stop();
    }

    int addTask(int timeoutMs, std::function<void(void*)> callback, void *args)
    {
        std::lock_guard<std::mutex> lock(mtx);
        auto now = std::chrono::steady_clock::now();
        auto adaptedCallback = [callback, args](void *ptr) {
            callback(args);
        };
        Task task{nextId(), now + std::chrono::milliseconds(timeoutMs), adaptedCallback, args};
        taskQueue.push(task);
        taskMap[task.id] = task;
        cv.notify_all();
        return task.id;
    }

    void removeTask(int taskId)
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (taskMap.find(taskId) != taskMap.end()) {
            taskMap.erase(taskId);
        }
        cv.notify_all();
    }

    void stop()
    {
        running = false;
        cv.notify_all();
        if (workerThread.joinable()) {
            workerThread.join();
        }
    }

private:
    void worker()
    {
        while (running) {
            std::unique_lock<std::mutex> lock(mtx);
            if (taskQueue.empty()) {
                cv.wait(lock);
                continue;
            }

            Task task = taskQueue.top();
            if (taskMap.find(task.id) == taskMap.end()) {
                taskQueue.pop();
                continue;
            }

            auto now = std::chrono::steady_clock::now();
            if (now >= task.timeout) {
                task.callback(task.args);
                taskQueue.pop();
                taskMap.erase(task.id);
            } else {
                cv.wait_until(lock, task.timeout);
            }
        }
    }

    int nextId()
    {
        static std::atomic<int> id{0};
        return ++id;
    }
};
#endif // MEDIA_XCOLLIE_H