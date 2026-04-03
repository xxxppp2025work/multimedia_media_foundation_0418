/*
 * Copyright (C) 2024 Huawei Device Co., Ltd.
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

#include <gtest/gtest.h>
#include <string>
#include <atomic>
#include <chrono>
#include <thread>
#define HST_LOG_TAG "Task"
#include "osal/task/task.h"
#include "common/log.h"
#include "osal/task/pipeline_threadpool.h"

using namespace std;
using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::Media;

namespace OHOS {
namespace Media {
namespace TaskTimeoutUT {
class TaskTimeoutUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void);

    static void TearDownTestCase(void);

    void SetUp(void);

    void TearDown(void);

    Mutex mutex_;
    std::atomic<bool> isStop_{false};
    std::string groupId_ = "";
};

void TaskTimeoutUnitTest::SetUpTestCase(void) {}

void TaskTimeoutUnitTest::TearDownTestCase(void) {}

void TaskTimeoutUnitTest::SetUp(void)
{
    std::cout << "[SetUp]: SetUp!!!, test: ";
    const ::testing::TestInfo *testInfo_ = ::testing::UnitTest::GetInstance()->current_test_info();
    std::string testName = testInfo_->name();
    std::cout << testName << std::endl;
}

void TaskTimeoutUnitTest::TearDown(void)
{
    PipeLineThreadPool::GetInstance().DestroyThread(groupId_);
    std::cout << "[TearDown]: over!!!" << std::endl;
}

/**
 * @tc.name: PauseWithTimeout_Success
 * @tc.desc: PauseWithTimeout should complete normally when pause succeeds
 * @tc.type: FUNC
 */
HWTEST_F(TaskTimeoutUnitTest, PauseWithTimeout_Success, TestSize.Level1)
{
    std::shared_ptr<Task> task = std::make_shared<Task>("workTask", groupId_, TaskType::SINGLETON,
        TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    std::atomic<bool> shouldPause{false};
    
    task->RegisterJob([&]() {
        executeCount++;
        if (executeCount.load() > 3) {
            shouldPause.store(true);
        }
        if (shouldPause.load()) {
            return 10000000; 
        }
        return 10000; 
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    ASSERT_EQ(true, task->IsTaskRunning());
    
    task->PauseWithTimeout(5000); 
    
    ASSERT_EQ(false, task->IsTaskRunning());
    
    task->Stop();
}

/**
 * @tc.name: PauseWithTimeout_Triggered
 * @tc.desc: PauseWithTimeout should force stop when timeout is triggered
 * @tc.type: FUNC
 */
HWTEST_F(TaskTimeoutUnitTest, PauseWithTimeout_Triggered, TestSize.Level1)
{
    std::shared_ptr<Task> task = std::make_shared<Task>("workTask", groupId_, TaskType::SINGLETON,
        TaskPriority::NORMAL, true);
    
    std::atomic<bool> inLongRunningTask{false};
    std::atomic<bool> taskCompleted{false};
    
    task->RegisterJob([&]() {
        inLongRunningTask.store(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        inLongRunningTask.store(false);
        taskCompleted.store(true);
        return 10000000; 
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    ASSERT_EQ(true, task->IsTaskRunning());
    ASSERT_EQ(true, inLongRunningTask.load());
    
    task->PauseWithTimeout(1000); 
    
    ASSERT_EQ(false, task->IsTaskRunning());
    ASSERT_EQ(false, taskCompleted.load());
}

/**
 * @tc.name: PauseWithTimeout_MultipleCalls
 * @tc.desc: Multiple PauseWithTimeout calls should work correctly
 * @tc.type: FUNC
 */
HWTEST_F(TaskTimeoutUnitTest, PauseWithTimeout_MultipleCalls, TestSize.Level1)
{
    std::shared_ptr<Task> task = std::make_shared<Task>("workTask", groupId_, TaskType::SINGLETON,
        TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    
    task->RegisterJob([&]() {
        executeCount++;
        return 10000; 
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    task->PauseWithTimeout(5000);
    ASSERT_EQ(false, task->IsTaskRunning());
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    task->PauseWithTimeout(5000);
    ASSERT_EQ(false, task->IsTaskRunning());
    
    task->Stop();
}

/**
 * @tc.name: PauseWithTimeout_AlreadyPaused
 * @tc.desc: PauseWithTimeout on already paused task should work
 * @tc.type: FUNC
 */
HWTEST_F(TaskTimeoutUnitTest, PauseWithTimeout_AlreadyPaused, TestSize.Level1)
{
    std::shared_ptr<Task> task = std::make_shared<Task>("workTask", groupId_, TaskType::SINGLETON,
        TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    
    task->RegisterJob([&]() {
        executeCount++;
        return 10000; 
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    task->Pause();
    ASSERT_EQ(false, task->IsTaskRunning());
    
    task->PauseWithTimeout(1000);
    ASSERT_EQ(false, task->IsTaskRunning());
    
    task->Stop();
}

/**
 * @tc.name: PauseWithTimeout_ZeroTimeout
 * @tc.desc: PauseWithTimeout with zero timeout should trigger immediately
 * @tc.type: FUNC
 */
HWTEST_F(TaskTimeoutUnitTest, PauseWithTimeout_ZeroTimeout, TestSize.Level1)
{
    std::shared_ptr<Task> task = std::make_shared<Task>("workTask", groupId_, TaskType::SINGLETON,
        TaskPriority::NORMAL, true);
    
    std::atomic<bool> inLongRunningTask{false};
    
    task->RegisterJob([&]() {
        inLongRunningTask.store(true);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        inLongRunningTask.store(false);
        return 10000000; 
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    ASSERT_EQ(true, inLongRunningTask.load());
    
    task->PauseWithTimeout(0); 
    
    ASSERT_EQ(false, task->IsTaskRunning());
}

} 
} 
} 
