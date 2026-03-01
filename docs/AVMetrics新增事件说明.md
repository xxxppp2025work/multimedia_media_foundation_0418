# AVMetrics 新增事件说明 - multimedia_media_foundation

## 概述

本文档描述了 multimedia_media_foundation 代码仓中为 AVMetrics 新增的事件类型定义。

---

## 新增事件类型

### DFX_EVENT_DOWNLOAD_RATE_CHANGE

| 属性 | 值 |
|-----|------|
| 事件类型 | DFX_EVENT_DOWNLOAD_RATE_CHANGE |
| 触发时机 | 网络请求的平均下载速率相对于最近的平均下载速率变化 >15% |
| 适用源类型 | DFX_SOURCE_TYPE_URL_NETWORK, DFX_SOURCE_TYPE_MEDIASOURCE_NETWORK |

### DFX_EVENT_LOADING_ERROR

| 属性 | 值 |
|-----|------|
| 事件类型 | DFX_EVENT_LOADING_ERROR |
| 触发时机 | 加载数据时返回的错误信息，包括超时、服务器拒绝等网络数据请求错误 |
| 适用源类型 | 所有源类型 |

---

## 修改的文件

### interface/inner_api/common/event.h

**修改内容**:

在 `DfxEventType` 枚举中新增以下事件类型：

```cpp
enum struct DfxEventType : uint32_t {
    DFX_INFO_START = 0,
    DFX_INFO_PLAYER_VIDEO_LAG,
    DFX_INFO_PLAYER_AUDIO_LAG,
    DFX_INFO_PLAYER_STREAM_LAG,
    DFX_INFO_PLAYER_EOS_SEEK,
    DFX_INFO_PERF_REPORT,
    DFX_INFO_MEMORY_USAGE,
    DFX_EVENT_BUTT,
    DFX_EVENT_STALLING,
    DFX_EVENT_DOWNLOAD_RATE_CHANGE,  // 新增
    DFX_EVENT_LOADING_ERROR          // 新增
};
```

---

## 事件类型说明

### 1. DFX_EVENT_DOWNLOAD_RATE_CHANGE

用于监控网络加载速率变化，当速率变化超过15%时触发。

**关联事件**:
- multimedia_player_framework_3426 中的 `AV_METRICS_EVENT_LOADING_BITRATE`

### 2. DFX_EVENT_LOADING_ERROR

用于上报网络加载过程中的错误信息。

**关联事件**:
- multimedia_player_framework_3426 中的 `AV_METRICS_EVENT_LOADING_ERROR`

---

## 跨代码仓协作

本代码仓负责定义底层事件类型，multimedia_player_framework_3426 负责实现具体的事件处理逻辑和对外API。

### 事件类型映射

| multimedia_media_foundation | multimedia_player_framework_3426 |
|-------------------------|--------------------------------|
| DFX_EVENT_DOWNLOAD_RATE_CHANGE | AV_METRICS_EVENT_TYPE_LOADING_BITRATE (2) |
| DFX_EVENT_LOADING_ERROR | AV_METRICS_EVENT_TYPE_LOADING_ERROR (3) |

---

## 版本信息

- 创建日期: 2026-03-01
- 适用版本: HarmonyOS Next
