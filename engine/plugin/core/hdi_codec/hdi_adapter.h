/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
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

#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)

#ifndef HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#define HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#include "codec_component_manager.h"
#include <list>
#include "foundation/osal/thread/mutex.h"
#include "foundation/osal/thread/scoped_lock.h"
#include "interface/codec_plugin.h"
#include "OMX_Component.h"
#include "osal/thread/task.h"
#include "hdi_buffer_transfer.h"
#include "utils/blocking_queue.h"
namespace OHOS {
namespace Media {
namespace Plugin {
Status RegisterOneCodecPackage(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                               const std::string& packageName);
void UnRegisterOneCodecPackage(const std::string& packageName);

class HdiAdapter : public CodecPlugin {
public:
    explicit HdiAdapter(std::string name);
    ~HdiAdapter() override;
public:
    Plugin::Status Init() override;
    Plugin::Status Deinit() override;
    Plugin::Status Prepare() override;
    Plugin::Status Reset() override;
    Plugin::Status Start() override;
    Plugin::Status Stop() override;
    Plugin::Status GetParameter(Plugin::Tag tag, Plugin::ValueType& value) override;
    Plugin::Status SetParameter(Plugin::Tag tag, const Plugin::ValueType& value) override;

    std::shared_ptr<Plugin::Allocator> GetAllocator() override;
    Status QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;
    Status QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffer, int32_t timeoutMs) override;

    Status Flush() override;
    Status SetCallback(Callback* cb) override;
    Status SetDataCallback(DataCallback* dataCallback) override;
private:
    enum class EventTaskType {
        INVALID,
        RESOLUTION_CHANGE,
    };

    struct EventTask{
        EventTaskType type;
        Plugin::Any param;
    };

    class EventLoop : public OSAL::Task{
    public:
        explicit EventLoop(HdiAdapter* hdiAdapterPtr);
        ~EventLoop() override = default;
        void DoTask() override;
        void Stop() override;
        void AddTask(const EventTask& eventTask);
    private :
        OHOS::Media::BlockingQueue<EventTask> taskQueue_;
        HdiAdapter* hdiAdapter_;
    };

    void NotifyInputBufferDone(const std::shared_ptr<Buffer>& input);
    void NotifyOutputBufferDone(const std::shared_ptr<Buffer>& output);
    // HDI
    Status ConfigOmx();
    Status ConfigOmxPortDefine(PortIndex portIndex);
    Status ConfigOutPortBufType();
    Status ConfigInPortVideoFormat();
    // HDI callback
    static int32_t EventHandler(CodecCallbackType* self, OMX_EVENTTYPE event, EventInfo* info);
    static int32_t EmptyBufferDone(CodecCallbackType* self, int64_t appData, const OmxCodecBuffer* omxBuffer);
    static int32_t FillBufferDone(CodecCallbackType* self, int64_t appData, const OmxCodecBuffer* buffer);

    void WaitForEvent(OMX_U32 cmd);
    Status WaitForState(OMX_STATETYPE state);
    Status ChangeState(OMX_STATETYPE state);
    void HandleErrorEvent(OMX_U32 data1);
    void HandleCmdCompleteEvent(OMX_U32 data1, OMX_U32 data2);
    void HandleEventStateSet(OMX_U32 data1, OMX_U32 data2);
    void HandleEventFlush(OMX_U32 data1, OMX_U32 data2);
    Status HandlePortSettingsChangedEvent(OMX_U32 data1);
    Status HandleChangePortStateComplete(OMX_U32 data2, bool isActive);
    Status HandleResolutionChange(PortIndex portIndex);

    OMX_STATETYPE curState_ {OMX_StateInvalid};
    OMX_STATETYPE targetState_ {OMX_StateInvalid};
    OSAL::Mutex mutex_;
    OSAL::ConditionVariable cond_;
    int lastCmd_ = -2; // -1 for error cmd and -2 for invaild
    bool eventDone_ = false;
    struct CodecComponentType* codecComp_ {nullptr};
    struct CodecCallbackType* codecCallback_ {nullptr};
    CodecComponentManager* compManager_ {nullptr};
    uint32_t componentId_;
    std::string componentName_ {};
    CompVerInfo verInfo_ {};

    Callback* callback_ {nullptr};
    DataCallback* dataCallback_ {nullptr};
    uint32_t width_;
    uint32_t height_;
    int32_t stride_;
    VideoPixelFormat pixelFormat_ {0};
    uint32_t frameRate_;
    std::shared_ptr<EventLoop> eventLoop_ {};
    std::shared_ptr<HdiBufferTransfer> inBufTransfer_ {};
    std::shared_ptr<HdiBufferTransfer> outBufTransfer_ {};
    bool bufferConfigured_ {false};
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#endif
