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

#ifndef HISTREAMER_AUDIO_FDK_AAC_DECODER_PLUGIN_H
#define HISTREAMER_AUDIO_FDK_AAC_DECODER_PLUGIN_H

#include <functional>
#include <map>
#include "plugin/interface/codec_plugin.h"
#include "plugin/common/plugin_types.h"

#include "foundation/osal/thread/scoped_lock.h"

#include "aacdecoder_lib.h"

using FDKAAC_DECODER_T  = HANDLE_AACDECODER;

namespace OHOS {
namespace Media {
namespace Plugin {
class FDKAACDecoderPlugin : public CodecPlugin {
public:
    explicit FDKAACDecoderPlugin(std::string name);

    ~FDKAACDecoderPlugin() override;

    Status Init() override;

    Status Deinit() override;

    Status Prepare() override;

    Status Reset() override;

    Status Start() override;

    Status Stop() override;

    bool IsParameterSupported(Tag tag) override;

    Status GetParameter(Tag tag, ValueType& value) override;

    Status SetParameter(Tag tag, const ValueType& value) override;

    std::shared_ptr<Allocator> GetAllocator() override;

    Status SetCallback(const std::shared_ptr<Callback>& cb) override;

    Status QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;

    Status DequeueInputBuffer(std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;

    Status QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs) override;

    Status DequeueOutputBuffer(std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs) override;

    Status Flush() override;

    Status SetDataCallback(const std::weak_ptr<DataCallback>& dataCallback) override;

private:
    Status ReceiveBuffer();

    Status ReceiveBufferLocked(const std::shared_ptr<Buffer> &ioInfo);

    Status AudioDecoderAACMp4Open();

    void  AudioDecoderAACMp4Close();

    Status  AudioDecoderAACMp4Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer);

    FDKAAC_DECODER_T fdkAAC_;
    std::map<Tag, ValueType> audioParameter_ {};
    mutable OSAL::Mutex parameterMutex_ {};
    mutable OSAL::Mutex avMutex_ {};
    std::shared_ptr<Buffer> inBuffer_;
    std::shared_ptr<Buffer> outBuffer_;
};

} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_MINIMP4_AAC_DECODER_PLUGIN_H

