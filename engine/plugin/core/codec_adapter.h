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

#ifdef __cplusplus
extern "C" {
#endif
#include "codec_component_manager.h"
#include "hdf_base.h"
#include "libavcodec/codec.h"
#ifdef __cplusplus
};
#endif



namespace OHOS {
namespace Media {
namespace Plugin {
Status RegisterOneCodecPackage(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                               const std::string& packageName);
void UnRegisterOneCodecPackage(const std::string& packageName);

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

    Plugin::Status GetParameter(Plugin::Tag tag, Plugin::ValueType& value) override;

    Plugin::Status SetParameter(Plugin::Tag tag, const Plugin::ValueType& value) override;

    std::shared_ptr<Plugin::Allocator> GetAllocator() override;

    Plugin::Status SetCallback(Callback* cb) override;

    Status QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;

    Status QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs) override;

    Status Flush() override;

    Status SetDataCallback(DataCallback* dataCallback) override;

private:
    Status SendOutputBuffer();
    void ReleaseCodecHandle();
    Status CreateCodecHandle();
    int32_t GetParameterWrapper(uint32_t paramIndex, int8_t *paramStruct, uint32_t paramStructLen);
    int32_t SetParameterWrapper(uint32_t index, int8_t* paramStruct, uint32_t paramStructLen);
//
//    // hcodec callbacks
    friend int32_t OnEventWrapper(struct CodecCallbackType *self, enum OMX_EVENTTYPE event, struct EventInfo *info);
    friend int32_t EmptyBufferDoneWrapper(struct CodecCallbackType *self, int64_t appData, const struct OmxCodecBuffer *buffer);
    friend int32_t FillBufferDoneWrapper(struct CodecCallbackType *self, int64_t appData, const struct OmxCodecBuffer *buffer);
    int32_t InputBufferAvailable(OmxCodecBuffer *inBuf);
    int32_t OutputBufferAvailable(OmxCodecBuffer *outBuf);

    static Status UpdateCodecIoInfo(std::unique_ptr<uint8_t[]>& cacheInfo, size_t& ioInfoSize,
                                    const std::shared_ptr<Buffer>& buffer);
    Status FindThenPatchBuffer(std::shared_ptr<Plugin::Buffer>& buffer, const OmxCodecBuffer* ioInfo);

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
    std::shared_ptr<CodecComponentType> compType_ {};
    std::shared_ptr<CodecCallbackType> codecCallback_ {};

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
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CORE_CODEC_ADAPTER_H
