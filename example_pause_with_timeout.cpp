/*
 * PauseWithTimeout功能使用示例
 * 
 * 本示例演示如何使用新增的PauseWithTimeout功能
 */

#include "osal/task/task.h"
#include <atomic>
#include <chrono>
#include <thread>
#include <iostream>

using namespace OHOS::Media;

// 示例1：正常暂停场景
void Example1_NormalPause()
{
    std::cout << "=== 示例1：正常暂停 ===" << std::endl;
    
    auto task = std::make_shared<Task>("normalTask", "", TaskType::AUDIO, 
                                       TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    
    task->RegisterJob([&]() {
        executeCount++;
        std::cout << "任务执行次数: " << executeCount.load() << std::endl;
        
        if (executeCount.load() > 3) {
            return 10000000;  // 停止循环
        }
        return 10000;  // 10ms后再次执行
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "调用PauseWithTimeout(5000)..." << std::endl;
    task->PauseWithTimeout(5000);  // 5秒超时，任务会正常暂停
    
    std::cout << "任务是否运行: " << task->IsTaskRunning() << std::endl;
    task->Stop();
}

// 示例2：超时强制停止场景
void Example2_TimeoutStop()
{
    std::cout << "\n=== 示例2：超时强制停止 ===" << std::endl;
    
    auto task = std::make_shared<Task>("timeoutTask", "", TaskType::VIDEO, 
                                       TaskPriority::HIGH, true);
    
    std::atomic<bool> inLongOperation{false};
    std::atomic<bool> taskCompleted{false};
    
    task->RegisterJob([&]() {
        inLongOperation.store(true);
        std::cout << "开始执行长操作..." << std::endl;
        
        // 模拟长操作（3秒）
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        
        inLongOperation.store(false);
        taskCompleted.store(true);
        std::cout << "长操作完成" << std::endl;
        return 10000000;
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    std::cout << "任务正在运行，调用PauseWithTimeout(1000)..." << std::endl;
    // 1秒超时，任务正在执行3秒的操作，会超时并强制停止
    task->PauseWithTimeout(1000);
    
    std::cout << "任务是否运行: " << task->IsTaskRunning() << std::endl;
    std::cout << "任务是否完成: " << taskCompleted.load() << std::endl;
    std::cout << "长操作是否还在执行: " << inLongOperation.load() << std::endl;
}

// 示例3：多次调用PauseWithTimeout
void Example3_MultipleCalls()
{
    std::cout << "\n=== 示例3：多次调用 ===" << std::endl;
    
    auto task = std::make_shared<Task>("multiTask", "", TaskType::GLOBAL, 
                                       TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    
    task->RegisterJob([&]() {
        executeCount++;
        std::cout << "执行: " << execute)Count.load() << std::endl;
        return 10000;
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "第一次暂停..." << std::endl;
    task->PauseWithTimeout(5000);
    std::cout << "任务状态: " << task->IsTaskRunning() << std::endl;
    
    std::cout << "重新启动..." << std::endl;
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "第二次暂停..." << std::endl;
    task->PauseWithTimeout(5000);
    std::cout << "任务状态: " << task->IsTaskRunning() << std::endl;
    
    task->Stop();
}

// 示例4：已暂停任务上调用PauseWithTimeout
void Example4_AlreadyPaused()
{
    std::cout << "\n=== 示例4：已暂停任务 ===" << std::endl;
    
    auto task = std::make_shared<Task>("pausedTask", "", TaskType::SINGLETON, 
                                       TaskPriority::NORMAL, true);
    
    std::atomic<int> executeCount{0};
    
    task->RegisterJob([&]() {
        executeCount++;
        return std::chrono::milliseconds(10).count();
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    std::cout << "先调用Pause()..." << std::endl;
    task->Pause();
    std::cout << "任务状态: " << task->IsTaskRunning() << std::endl;
    
    std::cout << "在已暂停状态下调用PauseWithTimeout(1000)..." << std::endl;
    task->PauseWithTimeout(1000);
    std::cout << "任务状态: " << task->IsTaskRunning() << std::endl;
    
    task->Stop();
}

// 示例5：零超时时间
void Example5_ZeroTimeout()
{
    std::cout << "\n=== 示例5：零超时 ===" << std::endl;
    
    auto task = std::make_shared<Task>("zeroTask", "", TaskType::DECODER, 
                                       TaskPriority::MIDDLE, true);
    
    std::atomic<bool> inLongOperation{false};
    
    task->RegisterJob([&]() {
        inLongOperation.store(true);
        std::cout << "开始执行..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        inLongOperation.store(false);
        std::cout << "执行完成" << std::endl;
        return 10000000;
    });
    
    task->Start();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    
    std::cout << "调用PauseWithTimeout(0) - 立即超时..." << std::endl;
    task->PauseWithTimeout(0);  // 零超时，会立即触发强制停止
    
    std::cout << "任务状态: " << task->IsTaskRunning() << std::endl;
    std::cout << "长操作状态: " << inLongOperation.load() << std::endl;
}

// 示例6：多媒体播放器场景
void Example6_MediaPlayer()
{
    std::cout << "\n=== 示例6：多媒体播放器 ===" << std::endl;
    
    // 音频解码任务
    auto audioTask = std::make_shared<Task>("audioDecoder", "player", TaskType::AUDIO, 
                                           TaskPriority::HIGH, true);
    
    std::atomic<bool> audioRunning{false};
    audioTask->RegisterJob([&]() {
        audioRunning.store(true);
        std::cout << "解码音频帧..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return 10000;  // 10ms后再次执行
    });
    
    // 视频解码任务
    auto videoTask = std::make_shared<Task>("videoDecoder", "player", TaskType::VIDEO, 
                                           TaskPriority::HIGH, true);
    
    std::atomic<bool> videoRunning{false};
    videoTask->RegisterJob([&]() {
        videoRunning.store(true);
        std::cout << "解码视频帧..." << std::endl;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        return 10000;  // 10ms后再次执行
    });
    
    std::cout << "启动播放..." << std::endl;
    audioTask->Start();
    videoTask->Start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "暂停播放（最多等待2秒）..." << std::endl;
    audioTask->PauseWithTimeout(2000);
    videoTask->PauseWithTimeout(2000);
    
    std::cout << "音频任务状态: " << audioTask->IsTaskRunning() << std::endl;
    std::cout << "视频任务状态: " << videoTask->IsTaskRunning() << std::endl;
    
    std::cout << "恢复播放..." << std::endl;
    audioTask->Start();
    videoTask->Start();
    
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    std::cout << "停止播放..." << std::endl;
    audioTask->Stop();
    videoTask->Stop();
}

int main()
{
    std::cout << "PauseWithTimeout功能使用示例" << std::endl;
    std::cout << "==============================" << std::endl;
    
    Example1_NormalPause();
    Example2_TimeoutStop();
    Example3_MultipleCalls();
    Example4_AlreadyPaused();
    Example5_ZeroTimeout();
    Example6_MediaPlayer();
    
    std::cout << "\n所有示例执行完成" << std::endl;
    return 0;
}

/*
 * 编译命令：
 * g++ -std=c++17 -I./interface/inner_api -I./src/osal/task \
 *     example_pause_with_timeout.cpp -o example_pause_with_timeout
 *
 * 运行命令：
 * ./example_pause_with_timeout
 */
