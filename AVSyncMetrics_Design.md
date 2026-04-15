# AVSyncMetrics 音画同步统计功能设计文档

## 一、功能概述

新增 `EVENT_AV_SYNC_METRICS` 事件类型，用于提供音画不同步的次数以及此次播放的总计不同步时长，帮助开发者实时监控和评估音画同步质量。

## 二、新增内容

### 1. 事件类型定义 (event.h)

```cpp
enum struct EventType : uint32_t {
    // ... 其他事件
    EVENT_AV_SYNC_METRICS  // 音画同步统计信息
};
```

### 2. 数据结构定义 (event.h)

```cpp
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
```

### 3. VideoSinkFilter 新增统计变量

```cpp
// 音画同步统计相关
std::atomic<uint64_t> syncErrorCount_ {0};          // 音画不同步次数
std::atomic<uint64_t> totalSyncErrorDuration_ {0};  // 总不同步时长
std::atomic<uint64_t> keyFrameDropCnt_ {0};         // 关键帧丢帧数
std::atomic<int64_t> maxSyncDiff_ {0};              // 最大时间差
std::atomic<int64_t> totalSyncDiff_ {0};            // 累计时间差
std::atomic<uint64_t> syncDiffCount_ {0};           // 时间差计数
```

## 三、统计逻辑实现

### 1. 音画不同步检测逻辑 (CheckBufferLatenessMayWait)

**触发条件**: 视频帧延迟超过 40ms

```cpp
auto diff = nowCt + latency - ct4Buffer;

// 统计每次时间差
totalSyncDiff_ += abs(diff);
syncDiffCount_++;
maxSyncDiff_ = max(maxSyncDiff_, abs(diff));

if (diff > 0 && Plugin::HstTime2Ms(diff) > 40) {
    // 音画不同步
    syncErrorCount_++;                  // 不同步次数计数
    totalSyncErrorDuration_ += diff;    // 累计不同步时长
    
    MEDIA_LOG_W("buffer is too late, diff = %lld ms, sync error count = %llu",
                Plugin::HstTime2Ms(diff), syncErrorCount_.load());
}
```

**统计维度**:
- **不同步次数**: 每次延迟超过 40ms 即计数
- **不同步时长**: 累计每次延迟的时间差
- **最大时间差**: 记录最严重的一次不同步
- **平均时间差**: 累计时间差 / 检测次数

### 2. 丢帧统计增强

```cpp
// 关键帧延迟也记录（关键帧不丢弃但记录）
if (tooLate && (buffer->flag & BUFFER_FLAG_KEY_FRAME)) {
    keyFrameDropCnt_++;
    MEDIA_LOG_W("key frame is too late but not dropped, pts = %lld", buffer->pts);
}
```

### 3. 事件上报时机

**上报时机A**: 播放结束 (EOS)
```cpp
if (buffer->flag & BUFFER_FLAG_EOS) {
    ReportAVSyncMetrics();  // 上报完整的统计信息
}
```

**上报时机B**: 每秒周期性上报
```cpp
void VideoSinkFilter::CalcFrameRate() {
    OSAL::SleepFor(1000);  // 每秒统计
    
    if (syncErrorCount_ > 0) {
        // 上报当前的音画同步统计信息
        MEDIA_LOG_I("AVSync Metrics: syncErrorCount=%llu, totalSyncErrorDuration=%lld ms, "
                    "dropRate=%.2f%%, maxDiff=%lld ms, avgDiff=%lld ms",
                    metrics.syncErrorCount, Plugin::HstTime2Ms(metrics.totalSyncErrorDuration),
                    metrics.dropRate * 100, Plugin::HstTime2Ms(metrics.maxDiff),
                    Plugin::HstTime2Ms(metrics.avgDiff));
    }
}
```

## 四、使用方法

### 1. 监听事件

**应用层监听**:
```cpp
player->SetPlayerCallback([](const PlayerCallback::Info &info) {
    if (info.type == PlayerCallback::Info::Type::AV_SYNC_METRICS) {
        auto metrics = std::any_cast<AVSyncMetrics>(info.param);
        
        printf("音画不同步次数: %llu\n", metrics.syncErrorCount);
        printf("总不同步时长: %.2f 秒\n", 
               Plugin::HstTime2S(metrics.totalSyncErrorDuration));
        printf("丢帧率: %.2f%%\n", metrics.dropRate * 100);
        printf("最大时间差: %.2f ms\n", 
               Plugin::HstTime2Ms(metrics.maxDiff));
        printf("状态描述: %s\n", metrics.description.c_str());
        
        // 根据不同步次数和时长判断播放质量
        if (metrics.syncErrorCount > 10) {
            // 音画频繁不同步，建议优化
        }
    }
});
```

### 2. 日志监控

**实时监控日志**:
```bash
# 监控音画不同步事件
adb shell hilog | grep "AVSync Metrics"

# 监控不同步次数
adb shell hilog | grep "sync error count"

# 监控播放结束时的完整统计
adb shell hilog | grep "Final AVSync Metrics Report"
```

**日志输出示例**:
```
buffer is too late, diff = 45 ms, sync error count = 1
buffer is too late, diff = 52 ms, sync error count = 2

AVSync Metrics: syncErrorCount=2, totalSyncErrorDuration=97 ms, 
                dropRate=5.00%, maxDiff=52 ms, avgDiff=48 ms

Final AVSync Metrics Report:
  音画不同步次数: 2
  总不同步时长: 97 ms
  渲染帧数: 950
  丢帧数: 50
  丢帧率: 5.00%
  最大时间差: 52 ms
  平均时间差: 48 ms
  关键帧丢帧数: 0
  状态描述: 音画轻度不同步
```

## 五、数据解释

### 1. 关键指标说明

| 指标 | 含义 | 正常范围 | 异常阈值 |
|------|------|---------|---------|
| syncErrorCount | 不同步次数 | 0 | > 10次/分钟 |
| totalSyncErrorDuration | 累计不同步时长 | 0 | > 1秒/分钟 |
| dropRate | 丢帧率 | < 5% | > 10% |
| maxDiff | 最大时间差 | < 40ms | > 100ms |
| avgDiff | 平均时间差 | < 20ms | > 40ms |

### 2. 状态描述分类

```cpp
if (metrics.syncErrorCount == 0) {
    metrics.description = "音画同步良好，无不同步事件";
} else if (metrics.dropRate < 0.05) {
    metrics.description = "音画轻度不同步";
} else if (metrics.dropRate < 0.10) {
    metrics.description = "音画中度不同步";
} else {
    metrics.description = "音画严重不同步";
}
```

### 3. 质量评估标准

**优秀**:
- syncErrorCount = 0
- dropRate < 3%
- maxDiff < 40ms

**良好**:
- syncErrorCount < 5次
- dropRate < 5%
- maxDiff < 50ms

**一般**:
- syncErrorCount < 10次
- dropRate < 10%
- maxDiff < 100ms

**差**:
- syncErrorCount > 10次
- dropRate > 10%
- maxDiff > 100ms

## 六、应用场景

### 1. 播放质量监控

```cpp
// 实时监控播放质量
if (metrics.syncErrorCount > 10 && metrics.totalSyncErrorDuration > 1000 * HST_MSECOND) {
    // 音画频繁不同步且累计时长超过1秒
    // 建议：降低视频质量、优化解码器或调整同步策略
}
```

### 2. 性能优化依据

```cpp
// 根据统计数据优化播放策略
if (metrics.maxDiff > 200 * HST_MSECOND) {
    // 最大延迟超过200ms，严重卡顿
    // 建议：启用硬件解码、调整缓冲区大小
}

if (metrics.keyFrameDropCount > 0) {
    // 关键帧也延迟，严重影响画质
    // 建议：检查解码性能或降低视频分辨率
}
```

### 3. 用户体验分析

```cpp
// 记录用户播放体验
struct UserExperience {
    uint64_t playDuration;
    AVSyncMetrics syncMetrics;
    float userScore;  // 用户评分
};

// 分析不同步时长与用户体验的关系
if (syncMetrics.totalSyncErrorDuration > playDuration * 0.1) {
    // 不同步时长占播放时长超过10%
    userScore = "差";
}
```

## 七、测试验证

### 1. 功能测试

**测试用例1**: 正常播放
- 预期: syncErrorCount = 0
- 预期: totalSyncErrorDuration = 0
- 预期: description = "音画同步良好，无不同步事件"

**测试用例2**: 模拟延迟
- 方法: 降低解码性能
- 预期: syncErrorCount > 0
- 预期: totalSyncErrorDuration > 0
- 预期: maxDiff 和 avgDiff 正确统计

**测试用例3**: 播放结束
- 预期: 收到 EVENT_AV_SYNC_METRICS 事件
- 预期: 所有统计字段完整填充

### 2. 性能测试

**测试指标**:
- 统计开销 < 1ms
- 内存占用 < 100 bytes
- 日志输出不影响播放性能

### 3. 兼容性测试

- 支持所有视频格式
- 支持硬件解码和软件解码
- 支持不同帧率 (24fps - 60fps)

## 八、注意事项

### 1. 时间单位转换

所有时间相关字段使用 `HST_TIME_BASE` 单位，需要转换为毫秒显示：

```cpp
// 转换为毫秒
int64_t diffMs = Plugin::HstTime2Ms(metrics.maxDiff);

// 转换为秒
int64_t diffSec = Plugin::HstTime2S(metrics.totalSyncErrorDuration);
```

### 2. 事件触发时机

- EOS 时必定触发完整统计上报
- 每秒周期性上报（仅在有不同步事件时）
- Seek 后重置统计（FlushEnd）

### 3. 关键帧保护

关键帧即使延迟也不丢弃，但仍会记录延迟情况：
- keyFrameDropCount 记录关键帧延迟次数
- 这些延迟会计入 syncErrorCount

## 九、未来扩展

### 1. 实时监控接口

```cpp
// 提供实时查询接口
AVSyncMetrics GetRealtimeAVSyncMetrics();
```

### 2. 自定义阈值配置

```cpp
// 允许应用自定义不同步阈值
player->SetParameter(PARAM_KEY_AV_SYNC_THRESHOLD, 50);  // 50ms
```

### 3. 上报频率配置

```cpp
// 配置上报频率
player->SetParameter(PARAM_KEY_AV_SYNC_REPORT_INTERVAL, 5000);  // 5秒
```

## 十、总结

AVSyncMetrics 功能提供了完整的音画同步质量评估体系，包括：
- **次数统计**: 精确记录不同步发生次数
- **时长统计**: 累计不同步总时长
- **程度统计**: 最大/平均时间差
- **丢帧统计**: 丢帧数、丢帧率、关键帧丢帧数
- **状态描述**: 自动生成同步质量评价

开发者可通过监听 `EVENT_AV_SYNC_METRICS` 事件获取完整的统计信息，用于：
- 实时监控播放质量
- 分析用户体验问题
- 优化播放性能
- 制定改进策略