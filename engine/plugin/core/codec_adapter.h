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

#ifndef HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
#define HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H

#include "foundation/osal/thread/mutex.h"
#include "foundation/osal/thread/scoped_lock.h"
#include "interface/codec_plugin.h"
#include "plugin/interface/hcodec_plugin.h"

namespace OHOS {
namespace Media {
namespace Plugin {
Status RegisterOneCodecPackage(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                               const std::string& packageName,
                               const HCodec* hCodec);
void UnRegisterOneCodecPackage(const std::string& packageName);

class HCodecStub;

class CodecAdapter : public CodecPlugin {
public:
    explicit CodecAdapter(std::string name);
    ~CodecAdapter() override = default;
public:
    Plugin::Status Init() override;

    Plugin::Status Deinit() override;

    Plugin::Status Prepare() override;

    Plugin::Status Start() override;

    Plugin::Status Stop() override;

    bool IsParameterSupported(Plugin::Tag tag);

    Plugin::Status GetParameter(Plugin::Tag tag, Plugin::ValueType& value) override;

    Plugin::Status SetParameter(Plugin::Tag tag, const Plugin::ValueType& value) override;

    std::shared_ptr<Plugin::Allocator> GetAllocator() override;

    Plugin::Status SetCallback(Callback* cb) override;

    Status QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;

    Status DequeueInputBuffer(std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs);

    Status QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs) override;

    Status Flush() override;

    Status SetDataCallback(DataCallback* dataCallback) override;

private:
    Status SendOutputBuffer();
    void ReleaseCodecHandle();
    Status CreateCodecHandle();
//    int32_t GetParameterWrapper(Param& param);
//    int32_t SetParameterWrapper(const Param& param);
//
//    // hcodec callbacks
//    friend int32_t OnEventWrapper(UINTPTR userData, EventType event, uint32_t length, char eventData[]);
//    int32_t OnEvent(EventType event, uint32_t length, char eventData[]);
//    friend int32_t InputBufferAvailableWrapper(UINTPTR userData, CodecInputInfo *inBuf);
//    int32_t InputBufferAvailable(CodecInputInfo *inBuf);
//    friend int32_t OutputBufferAvailableWrapper(UINTPTR userData, CodecOutputInfo *outBuf);
//    int32_t OutputBufferAvailable(CodecOutputInfo *outBuf);

    static Status UpdateCodecInInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& inInfoSize,
                                    const std::shared_ptr<Buffer>& buffer);
    static Status UpdateCodecOutInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& outInfoSize,
                                    const std::shared_ptr<Buffer>& buffer);
//    void TransBuffer2CodecInputInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer,
//                                    CodecInputInfo* inputInfo,
//                                    bool clearBuffer);
//    void TransBuffer2CodecOutputInfo(const std::shared_ptr<Plugin::Buffer>& pluginBuffer,
//                                     CodecOutputInfo* outputInfo,
//                                     bool clearBuffer);
//    CodecBufferInfo* UpdateCodecBufferInfo(uint8_t* outPtr, size_t offset, size_t length, size_t capability);
//    Status FindThenPatchInBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const CodecInputInfo* inInfo);
//    Status FindThenPatchOutBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const CodecOutputInfo* outInfo);

    class ProtectedAddrBufferMap {
    public:
        ProtectedAddrBufferMap() = default;
        void Insert(const uint8_t* ptr, const std::shared_ptr<Buffer>& buffer)
        {
            OSAL::ScopedLock lock(mutex_);
            storage_.insert({ptr, buffer});
        }

        std::shared_ptr<Buffer> Erase(const uint8_t* ptr)
        {
            OSAL::ScopedLock lock(mutex_);
            auto ite = storage_.find(ptr);
            if (ite == storage_.end()) {
                return nullptr;
            } else {
                return ite->second;
            }
        }

        void Clear()
        {
            OSAL::ScopedLock lock(mutex_);
            storage_.clear();
        }
    private:
        OSAL::Mutex mutex_;
        std::map<const uint8_t*, std::shared_ptr<Buffer>> storage_;
    };
private:
    std::shared_ptr<Plugin::HCodec> hCodec_ {};
    std::shared_ptr<Plugin::HCodecStub> stub_ {};

//    OSAL::Mutex handleMutex_{};
//    CODEC_HANDLETYPE handle_ {nullptr}; // = new (std::nothrow) AudioFfmpegDecoderHdiPlugin(g_codecMap.find(name)->second);
    void* handle_ {nullptr};

    //
    ::CodecCallbackType callback_ {};

    DataCallback* pluginDataCallback_ {};

    // cache
    std::unique_ptr<uint8_t[]> cacheInputIoInfo_ {};
    size_t cacheInputIoInfoSize_ {0};

    std::unique_ptr<uint8_t[]> cacheQueueOutputIoInfo_ {};
    size_t cacheQueueOutputIoInfoSize_ {0};

    std::unique_ptr<uint8_t[]> cacheDequeueOutputIoInfo_ {};
    size_t cacheDequeueOutputIoInfoSize_ {0};

    std::unique_ptr<uint8_t[]> cacheCodecBufferInfo_ {};

    ProtectedAddrBufferMap bufferMap_ {};

//    Param* param_ {};
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
