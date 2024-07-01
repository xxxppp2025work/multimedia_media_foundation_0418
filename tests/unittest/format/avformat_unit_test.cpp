/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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
#include "unittest_log.h"
#include <cstdlib>
#include <string>
#include <cmath>
#include <chrono>
#include <iostream>
#include <sstream>
#include "common/status.h"
#include "securec.h"
#define HST_LOG_TAG "Task"
#include "osal/task/task.h"
#include "osal/task/condition_variable.h"
#include "cpp_ext/memory_ext.h"
#include "common/log.h"

using namespace std;
using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::Media;

namespace OHOS {
namespace Media {
namespace MetaFuncUT {
class TaskInnerUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void);

    static void TearDownTestCase(void);

    void SetUp(void);

    void TearDown(void);

    ConditionVariable cv;
    std::shared_ptr<Task> task1 = nullptr;
    std::shared_ptr<Task> task2 = nullptr;
    std::shared_ptr<Task> task3 = nullptr;
    std::shared_ptr<Task> task4 = nullptr;
    std::shared_ptr<Task> task5 = nullptr;
    std::shared_ptr<Task> task6 = nullptr;
    std::shared_ptr<Task> task7 = nullptr;
    std::shared_ptr<Task> task8 = nullptr;
    std::shared_ptr<Task> task9 = nullptr;
    std::shared_ptr<Task> task10 = nullptr;
    std::shared_ptr<Task> task01 = nullptr;
    std::shared_ptr<Task> task02 = nullptr;
    std::shared_ptr<Task> task03 = nullptr;
    std::shared_ptr<Task> task04 = nullptr;
    std::shared_ptr<Task> task05 = nullptr;
    std::shared_ptr<Task> task06 = nullptr;
    std::shared_ptr<Task> task07 = nullptr;
    std::shared_ptr<Task> task08 = nullptr;
    std::shared_ptr<Task> task09 = nullptr;
    Mutex mutex_;
    std::atomic<bool> isStop_{false};
    std::string modifyMsg_ = "";
};

void TaskInnerUnitTest::SetUpTestCase(void) {}

void TaskInnerUnitTest::TearDownTestCase(void) {}

void TaskInnerUnitTest::SetUp(void)
{
    std::cout << "[SetUp]: SetUp!!!, test: ";
    const ::testing::TestInfo *testInfo_ = ::testing::UnitTest::GetInstance()->current_test_info();
    std::string testName = testInfo_->name();
    std::cout << testName << std::endl;
    task1 = std::make_shared<Task>("workTask1");
    task2 = std::make_shared<Task>("workTask2");
    task3 = std::make_shared<Task>("workTask3");
    task4 = std::make_shared<Task>("workTask4");
    task5 = std::make_shared<Task>("workTask5");
    task6 = std::make_shared<Task>("workTask6");
    task7 = std::make_shared<Task>("workTask7");
    task8 = std::make_shared<Task>("workTask8");
    task9 = std::make_shared<Task>("workTask9");
    task10 = std::make_shared<Task>("workTask10");
    task01 = std::make_shared<Task>("workTask01");
    task02 = std::make_shared<Task>("workTask02");
    task03 = std::make_shared<Task>("workTask03");
    task04 = std::make_shared<Task>("workTask04");
    task05 = std::make_shared<Task>("workTask05");
    task06 = std::make_shared<Task>("workTask06");
    task07 = std::make_shared<Task>("workTask07");
    task08 = std::make_shared<Task>("workTask08");
    task09 = std::make_shared<Task>("workTask09");
}

void TaskInnerUnitTest::TearDown(void)
{
    task1 = nullptr;
    task1 = nullptr;
    task2 = nullptr;
    task3 = nullptr;
    task4 = nullptr;
    task5 = nullptr;
    task6 = nullptr;
    task7 = nullptr;
    task8 = nullptr;
    task9 = nullptr;
    task10 = nullptr;
    task01 = nullptr;
    task02 = nullptr;
    task03 = nullptr;
    task04 = nullptr;
    task05 = nullptr;
    task06 = nullptr;
    task07 = nullptr;
    task08 = nullptr;
    task09 = nullptr;
    std::cout << "[TearDown]: over!!!" << std::endl;
}

/**
 * @tc.name: TaskNotRunning
 * @tc.desc: TaskNotRunning
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskNotRunning, TestSize.Level1)
{
    bool rtv = task1->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}

/**
 * @tc.name: TaskRegisterJobNotRunning
 * @tc.desc: TaskRegisterJobNotRunning
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobNotRunning, TestSize.Level1)
{
    task2->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobNotRunning running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    bool rtv = task2->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}


/**
 * @tc.name: TaskRegisterJobRun
 * @tc.desc: TaskRegisterJobRun
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobRun, TestSize.Level1)
{
    task3->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobRun running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task3->Start();
    sleep(1);
    bool rtv = task3->IsTaskRunning();
    EXPECT_EQ(true, rtv);
}

/**
 * @tc.name: TaskRegisterJobPause
 * @tc.desc: TaskRegisterJobPause
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobPause, TestSize.Level1)
{
    task4->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobPause running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task4->Start();
    task4->Pause();
    sleep(1);
    bool rtv = task4->IsTaskRunning();
    EXPECT_EQ(false, rtv);
    task4->Pause();
    sleep(1);
    rtv = task4->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}

/**
 * @tc.name: TaskJobPauseResume
 * @tc.desc: TaskJobPauseResume
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskJobPauseResume, TestSize.Level1)
{
    task5->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskJobPauseResume running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task5->Start();
    task5->Pause();
    sleep(1);
    bool rtv = task5->IsTaskRunning();
    EXPECT_EQ(false, rtv);
    task5->Start();
    sleep(1);
    rtv = task5->IsTaskRunning();
    EXPECT_EQ(true, rtv);
}


/**
 * @tc.name: TaskRegisterJobPauseAsync
 * @tc.desc: TaskRegisterJobPauseAsync
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobPauseAsync, TestSize.Level1)
{
    task6->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobPauseAsync running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task6->Start();
    task6->PauseAsync();
    sleep(1);
    bool rtv = task6->IsTaskRunning();
    EXPECT_EQ(false, rtv);
    task6->PauseAsync();
    sleep(1);
    rtv = task6->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}


/**
 * @tc.name: TaskRegisterJobStopAsync
 * @tc.desc: TaskRegisterJobStopAsync
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobStopAsync, TestSize.Level1)
{
    task7->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobStopAsync running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task7->Start();
    sleep(1);
    task7->StopAsync();
    sleep(1);
    bool rtv = task7->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}

/**
 * @tc.name: TaskRegisterJobStop
 * @tc.desc: TaskRegisterJobStop
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobStop, TestSize.Level1)
{
    task8->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobStop running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task8->Start();
    sleep(2);
    task8->Stop();
    sleep(1);
    bool rtv = task8->IsTaskRunning();
    EXPECT_EQ(false, rtv);
}

/**
 * @tc.name: TaskRegisterJobStopResume
 * @tc.desc: TaskRegisterJobStopResume
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskRegisterJobStopResume, TestSize.Level1)
{
    task9->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskRegisterJobStopResume running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) { //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task9->Start();
    sleep(2);
    task9->Stop();
    sleep(1);
    task9->Start();
    sleep(1);
    bool rtv = task9->IsTaskRunning();
    EXPECT_EQ(true, rtv);
}

/**
 * @tc.name: TaskJobPauseStopResumeStart
 * @tc.desc: TaskJobPauseStopResumeStart
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, TaskJobPauseStopResumeStart, TestSize.Level1)
{
    task10->RegisterJob([this]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskJobPauseStopResumeStart running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 5) { //5 second
                this->modifyMsg_ = "middle";
            }
            if (count > 20) { //20 second
                runningState = false;
            }
        }
        return 0;
    });
    task10->Start();
    sleep(3);
    task10->Pause();
    sleep(2);
    task10->Start();
    sleep(2);
    task10->Stop();
    sleep(1);
    EXPECT_EQ("middle", modifyMsg_);
    task10->Start();
    sleep(1);
    bool rtv = task10->IsTaskRunning();
    EXPECT_EQ(true, rtv);
}

/**
 * @tc.name: WaitFor_Succ
 * @tc.desc: WaitFor_Succ
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, WaitFor_Succ, TestSize.Level1)
{
    AutoLock lock(mutex_);
    task01->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Succ running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task01->Start();
    int timeoutMs = 1000;
    isStop_.store(true);
    auto rtv = cv.WaitFor(lock, timeoutMs, [this] { return isStop_.load(); });
    EXPECT_EQ(true, rtv);
}

/**
 * @tc.name: WaitFor_Failed
 * @tc.desc: WaitFor_Failed
 * @tc.type: FUNC
 */
HWTEST_F(TaskInnerUnitTest, WaitFor_Failed, TestSize.Level1)
{
    AutoLock lock(mutex_);
    task02->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Failed running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });
    task02->Start();
    int timeoutMs = 100;
    isStop_.store(false);
    auto start = std::chrono::high_resolution_clock::now();
    auto rtv = cv.WaitFor(lock, timeoutMs, [this] { return isStop_.load(); });
    auto end = std::chrono::high_resolution_clock::now();
    int64_t diff = static_cast<int64_t>(static_cast<std::chrono::duration<double>>(end - start).count() * 1000);
    EXPECT_EQ(false, rtv);
    EXPECT_TRUE((std::abs(static_cast<int>(diff) - timeoutMs) < 20) || (diff < 5));
    MEDIA_LOG_I("Wait Time Diff: " PUBLIC_LOG_D64, diff);
}

HWTEST_F(TaskInnerUnitTest, TaskRegisterJobPause, TestSize.Level1)
{
    AutoLock lock(mutex_);
    task03->RegisterJob([this]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task TaskJobPauseStopResumeStart running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 5) { //5 second
                this->modifyMsg_ = "middle";
            }
            if (count > 20) { //20 second
                runningState = false;
            }
        }
        return 0;
    });
    task03->Start();///开始运行
    sleep(3);
    task03->pause();
    // 验证Pause成功，可以通过检查runningState_或IsTaskRunning()方法
    EXPECT_FALSE(task03->IsTaskRunning());

    // 现在调用 UpdateDelayTime 应该能够进入分支，因为任务现在是 PAUSED 状态
    task03->UpdateDelayTime(1000); 

    // 验证 topProcessUs_ 是否未更新，因为在 PAUSED 状态下不应该更新
    int64_t currentTimeUs = GetNowUs(); // 获取当前时间的微秒数
    EXPECT_EQ(task03->topProcessUs_, currentTimeUs);

    // 停止任务
    task03->Stop();

    // 再次调用 UpdateDelayTime，即使任务已停止，这将测试停止状态下的行为
    task03->UpdateDelayTime(1000); 
    EXPECT_EQ(task03->topProcessUs_, currentTimeUs);
     // 预期 topProcessUs_ 没有变化

    int timeoutMs = 1000;
    isStop_.store(false);

    auto start = std::chrono::steady_clock::now();

    auto rtv = cv.WaitFor(lock, timeoutMs, [this] { return isStop_.load(); });
    auto end = std::chrono::steady_clock::now();
    auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    // 断言条件变量超时返回false
    EXPECT_FALSE(rtv);

    // 断言等待时间在合理范围内
    EXPECT_TRUE(std::abs(static_cast<int>(diff) - 1000) < 20 || diff < 5);

    // 设置isStop_为true，以便其他可能的WaitFor调用可以返回
    isStop_.store(true);

    MEDIA_LOG_I("Wait Time Diff: " PUBLIC_LOG_D64, diff);
} // namespace MetaFuncUT

//Task04StopInOwnThread - task04 在自己的线程中停止
HWTEST_F(TaskInnerUnitTest, Task04StopInOwnThread, TestSize.Level1) {
    AutoLock lock(mutex_);

    // 注册 task04 的作业
    task04->RegisterJob([]() {
        bool runningState = true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task04 running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10) {
                runningState = false;
            }
        }
        return 0;
    });

    // 启动 task04
    task04->Start();

    // 等待任务运行一段时间后再进行停止操作
    sleep(3);

    // 模拟 task04 在自己的线程中停止任务
    if (task04->pipelineThread_->IsRunningInSelf()) {
        MEDIA_LOG_W_T(PUBLIC_LOG_S " Stop done in self task", task04->name_.c_str());
        task04->Stop();
        EXPECT_EQ(task04->runningState_, RunningState::STOPPED);
        EXPECT_EQ(task04->topProcessUs_, -1);
    } else {
        // 如果不是在自己的线程中，记录错误
        MEDIA_LOG_E("Task04 is not running in its own thread when stopping.");
    }

    // 清理 task04 资源
    task04->DeInit();
}
//Task05StopNotInOwnThread - task05 在非自己的线程中停止
HWTEST_F(TaskInnerUnitTest, Task05StopNotInOwnThread, TestSize.Level1) {
    AutoLock lock(mutex_);

    // 注册 task05 的作业
    task05->RegisterJob([]() {
        bool runningState = true;
        while (runningState) {
            MEDIA_LOG_I("Task05 running");
            sleep(1);
            // 注意：这里没有停止的条件，因为我们要测试在非自己的线程中停止的情况
        }
        return 0;
    });

    // 启动 task05
    task05->Start();

    // 立即停止 task05，模拟在非自己的线程中停止任务
    task05->Stop();

    // 验证任务状态是否变为 STOPPED
    EXPECT_EQ(task05->IsTaskRunning(), false);
    EXPECT_EQ(task05->runningState_, RunningState::STOPPED);
    EXPECT_EQ(task05->topProcessUs_, -1);

    // 由于我们不在自己的线程中停止，不应该记录 "Stop done in self task" 日志
    // 这里需要根据实际的日志检查机制来编写验证逻辑

    // 清理 task05 资源
    task05->DeInit();
}

// Test case for SubmitJobOnce function
HWTEST_F(TaskInnerUnitTest, TestSubmitJobOnce, TestSize.Level1) {
    AutoLock lock(mutex_);

    // Register a job with the task
    task06->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Succ running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });

    // Submit a one-time job with no delay and without waiting for completion
    task06->SubmitJobOnce([] {}, 0, false);

    // Since there is no waiting, we expect the job to be in the queue
    EXPECT_FALSE(task->msgQueue_.empty());

    // Cleanup
    task06->DeInit();
}

// Test case for SubmitJob function with a delay
HWTEST_F(TaskInnerUnitTest, TestSubmitJobWithDelay, TestSize.Level1) {
    AutoLock lock(mutex_);

    // Register a job with the task
    task07->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Succ running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });

    // Submit a job with a delay of 1000 microseconds and wait for completion
    const int64_t delayUs = 1000;
    task07->SubmitJobOnce([] {}, delayUs, true);

    // Since we are waiting, we expect the job to have been executed and the queue to be empty
    EXPECT_TRUE(task->msgQueue_.empty());

    // Cleanup
    task07->DeInit();
}

// Test case for UpdateTop function
HWTEST_F(TaskInnerUnitTest, TestUpdateTop, TestSize.Level1) {
    AutoLock lock(mutex_);

    // 启动任务
    task08->Start();

    // 注册一个简单的作业，该作业什么也不做，只是返回一个固定的延迟时间
   task08->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Succ running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });

    // 提交一个立即执行的作业
    task08->SubmitJob([] {}, 0, false);

    // 提交一个带延迟的作业
    const int64_t delayUs = 2000; // 2秒的微秒数
    task08->SubmitJobOnce([] {}, delayUs, false);

    // 等待足够的时间以确保第二个作业可以被处理
    std::this_thread::sleep_for(std::chrono::microseconds(delayUs + 1000));

    // 更新下一个要处理的作业时间
    task08->UpdateTop();

    // 验证立即执行的作业是否被优先处理
    EXPECT_TRUE(task08->topProcessUs_ <= GetNowUs());

    // 清理资源
    task08->Stop();
    task08->DeInit();
}

// Test case for InsertJob function
HWTEST_F(TaskInnerUnitTest, TestInsertJob, TestSize.Level1) {
    AutoLock lock(mutex_);

    // 模拟当前时间，为了测试用例的可重复性，我们这里使用一个固定的时间值
    // 实际使用时应使用 GetNowUs() 获取当前时间
    int64_t nowUs = 1000000; // 假设当前时间为 1000000 微秒

    // 测试数据
    task09->RegisterJob([]() {
        bool runningState =true;
        int count = 0;
        while (runningState) {
            count++;
            MEDIA_LOG_I("Task WaitFor_Succ running at " PUBLIC_LOG_U32, count);
            sleep(1);
            if (count > 10){ //10 second
                runningState = false;
            }
        }
        return 0;
    });
    const int64_t delayUs = 5000; // 延迟 5000 微秒
    bool inJobQueue = true; // 选择插入到 jobQueue_

    // 插入作业之前，记录 topProcessUs_ 的初始值
    int64_t initialTopProcessUs = task09->topProcessUs_;

    // 调用 InsertJob 插入作业
    int64_t processTime = task09->InsertJob(job, delayUs, inJobQueue);

    // 验证 processTime 是否正确计算
    EXPECT_EQ(processTime, nowUs + delayUs);

    // 验证作业是否被添加到正确的队列
    if (inJobQueue) {
        EXPECT_TRUE(task09->jobQueue_.count(processTime) > 0);
    } else {
        EXPECT_TRUE(task09->msgQueue_.count(processTime) > 0);
    }

    // 验证 topProcessUs_ 是否更新
    if (processTime < initialTopProcessUs || initialTopProcessUs == -1) {
        EXPECT_EQ(task09->topProcessUs_, processTime);
    } else {
        EXPECT_EQ(task09->topProcessUs_, initialTopProcessUs);
    }

    // 清理资源
    task09->DeInit();
}

} // namespace Media
} // namespace OHOS
