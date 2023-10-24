/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#include "inner_api/module/media_codec.h"
#include "inner_api/plugin/plugin_types.h"

#define INPUT_BUFFER_QUEUE_NAME "MediaCodecInputBufferQueue"

namespace OHOS {
namespace Media {

    Plugin::Status MediaCodec::Init(const std::string &mime, bool isEncoder) {
        if (state_ != CodecState::UNINITIALIZED) {
            return Plugin::Status::ERROR_INVALID_OPERATION;
        }
        isEncoder_ = isEncoder;
        codecPlugin_ = std::make_shared<CodecPlugin>();
        state_ = CodecState::INITIALIZED;
        return Plugin::Status::OK;
    }

    Status MediaCodec::Init(const std::string &name) {
        if (state_ != CodecState::UNINITIALIZED) {
            return Status::INVALID_STATE;
        }
        codecPlugin_ = std::make_shared<CodecPlugin>();
        state_ = CodecState::INITIALIZED;
        return Status::OK;
    }


    Status MediaCodec::Configure(const std::shared_ptr<Meta> meta) {
        if (state_ != CodecState::INITIALIZED && state_ != CodecState::CONFIGURING) {
            return Status::IVALID_STATE;
        }
        codecPlugin_->SetParameter(meta);
        state_ = CodecState::CONFIGURING;
        return Status::OK;
    }

    Status MediaCodec::SetOutputBufferQueue(std::shared_ptr<AVBufferQueueProducer> bufferQueueProducer) {
        if (state_ != CodecState::INITIALIZED && state_ != CodecState::CONFIGURING) {
            return Status::IVALID_STATE;
        }
        outputBufferQueueProducer_ = bufferQueueProducer;
        isBufferMode_ = true;
        state_ = CodecState::CONFIGURING;
        return Status::OK;
    }

    Status MediaCodec::SetCodecCallback(CodecCallback* codecCallback) {
        if (state_ != CodecState::INITIALIZED && state_ != CodecState::CONFIGURING) {
            return Status::IVALID_STATE;
        }
        codecCallback_ = codecCallback;
        codecPlugin_->SetDataCallback(this);
        state_ = CodecState::CONFIGURING;
        return Status::OK;
    }

    Status MediaCodec::SetOutputSurface(sptr<Surface> surface) {
        if (state_ != CodecState::INITIALIZED && state_ != CodecState::CONFIGURING) {
            return Status::IVALID_STATE;
        }
        state_ = CodecState::CONFIGURING;
        isSurfaceMode_ = true;
        return Status::OK;
    }

    Status MediaCodec::Prepare() {
        if (state_ != CodecState::CONFIGURING) {
            return Status::IVALID_STATE;
        }
        if (isBufferMode_ && isSurfaceMode_) {
            return Status::ERROR;
        }
        Status ret = Status::OK;
        ret = PrepareInputBufferQueue();
        if (ret != Status::OK) {
            return ret;
        }
        ret = PrepareOutputBufferQueue();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::CONFIGURED;
        return ret;
    }

    std::shared_ptr<AVBufferQueueProducer> MediaCodec::GetInputBufferQueue() {
        if (state_ != CodecState::CONFIGURED) {
            return nullptr;
        }
        if (isSurfaceMode_) {
            return nullptr;
        }
        isBufferMode_ = true;
        return inputBufferQueueProducer_;
    }

    sptr<Surface> MediaCodec::GetInputSurface() {
        if (state_ != CodecState::CONFIGURED) {
            return nullptr;
        }
        if (isBufferMode_) {
            return nullptr;
        }
        isSurfaceMode_ = true;
        return nullptr;
    }

    Status MediaCodec::Start() {
        if (state_ != CodecState::CONFIGURED && state_ != CodecState::FLUSHED) {
            return Status::INVALID_STATE;
        }
        Status ret = Status::OK;
        state_ = CodecState::STARTING;
        ret = codecPlugin_->Start();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::STARTED;
        return ret;
    }

    Status MediaCodec::Stop() {
        if (state_ == CodecState::INITIALIZED  || state_ == CodecState::CONFIGURING
            || state_ == CodecState::CONFIGURED || state_ == CodecState::STOPPING) {
            return Status::OK;
        }
        Status ret = Status::OK;
        state_ = CodecState::STOPPING;
        ret = codecPlugin_->Stop();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::CONFIGURED;
        return ret;
    }

    Status MediaCodec::Flush() {
        if (state_ == CodecState::FLUSHED) {
            return Status::OK;
        }
        if (state_ != CodecState::STARTING) {
            return Status::INVALID_STATE;
        }
        Status ret = Status::OK;
        state_ = CodecState::FLUSHING;
        ret = codecPlugin_->Flush();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::FLUSHED;
        return ret;
    }

    Status MediaCodec::Reset() {
        Status ret = Status::OK;
        if (state_ == CodecState::RELEASING || state_ == CodecState::UNINITIALIZED) {
            return Status::OK;
        }
        if (state_ == CodecState::CONFIGURING || state_ == CodecState::CONFIGURED) {
            state_ = CodecState::UNINITIALIZED;
            return Status::OK;
        }
        ret = codecPlugin_->Reset();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::UNINITIALIZED;
        return ret;
    }

    Status MediaCodec::Release() {
        Status ret = Status::OK;
        if (state_ == CodecState::RELEASING || state_ == CodecState::UNINITIALIZED) {
            return Status::OK;
        }
        if (state_ == CodecState::CONFIGURING || state_ == CodecState::CONFIGURED) {
            state_ = CodecState::UNINITIALIZED;
            return Status::OK;
        }
        state_ = CodecState::RELEASING;
        ret = codecPlugin_->Release();
        if (ret != Status::OK) {
            return ret;
        }
        state_ = CodecState::UNINITIALIZED;
        return ret;
    }

    Status MediaCodec::NotifyEOS() {
        return Status::OK;
    }

    Status MediaCodec::SetParameter(const std::shared_ptr<Meta> parameter) {
        codecPlugin_->SetParameter(parameter);
        return Status::OK;
    }

    std::shared_ptr<Meta> MediaCodec::GetOutputFormat() {
        std::shared_ptr<Meta> outputFormat = std::make_shared<Meta>();
        codecPlugin_->GetParameter(outputFormat);
        return outputFormat;
    }

    Status MediaCodec::PrepareInputBufferQueue() {
        Status ret = Status::OK;
        std::vector<std::shared_ptr<AVBuffer>> inputBuffers;
        ret = codecPlugin_->GetInputBuffers(&inputBuffers);
        if (ret != Status::OK) {
            return ret;
        }
        if (inputBuffers.size() == 0) {
            int inputBufferSize = 5;
            inputBufferQueue_ = AVBufferQueue::Create(INPUT_BUFFER_QUEUE_NAME, inputBufferSize);
            Meta inputBufferConfig = std::make_shared<Meta>();
            ret = codecPlugin_->GetParameter(inputBufferConfig);
            int32_t capacity = inputBufferConfig.get("bufferSize");
            if (ret != Status::OK) {
                return ret;
            }
            for (int i = 0; i < inputBufferSize; i++) {
                std::shared_ptr<AVAllocator> avAllocator =
                    AVAllocatorFactory::CreateSharedAllocator(MemoryFlag::MEMORY_READ_WRITE);
                std::shared_ptr<AVBuffer> inputBuffer = AVBuffer::CreateAVBuffer(avAllocator, capacity);
                inputBufferQueue_->AttachBuffer(inputBuffer);
            }
        } else {
            inputBufferQueue_ = AVBufferQueue::Create(INPUT_BUFFER_QUEUE_NAME, inputBuffers.size());
            for (int i = 0; i < inputBuffers.size(); i++) {
                inputBufferQueue_->AttachBuffer(inputBuffers[i]);
            }
        }
        inputBufferQueueProducer_ = inputBufferQueue_->GetProducer();
        inputBufferQueueConsumer_ = inputBufferQueue_->GetConsumer();
        inputBufferQueueConsumer_->SetConsumerListener([this] {ProcessInputBuffer();});
        return ret;
    }

    Status MediaCodec::PrepareOutputBufferQueue() {
        Status ret = Status::OK;
        std::vector<std::shared_ptr<AVBuffer>> outputBuffers;
        ret = codecPlugin_->GetOutputBuffers(&outputBuffers);
        if (ret != Status::OK) {
            return ret;
        }
        if (outputBuffers.size() == 0) {
            int outputBufferSize = 5;
            Meta outputBufferConfig = std::make_shared<Meta>();
            ret = codecPlugin_->GetParameter(outputBufferConfig);
            if (ret != Status::OK) {
                return ret;
            }
            for (int i = 0; i < outputBufferSize; i++) {
                std::shared_ptr<AVAllocator> avAllocator =
                    AVAllocatorFactory::CreateSharedAllocator(MemoryFlag::MEMORY_READ_WRITE);
                std::shared_ptr<AVBuffer> outputBuffer = AVBuffer::CreateAVBuffer(avAllocator, capacity);
                outputBufferQueueProducer_->AttachBuffer(outputBuffer);
            }
        } else {
            for (int i = 0; i < outputBuffers.size(); i++) {
                outputBufferQueueProducer_->AttachBuffer(outputBuffers[i]);
            }
        }
        return ret;
    }

    void MediaCodec::ProcessInputBuffer() {
        Status ret = Status::OK;
        std::shared_ptr<AVBuffer> filledInputBuffer = std::make_shared<AVBuffer>();
        ret = inputBufferQueueConsumer_->AcquireBuffer(&filledInputBuffer);
        if (ret != Status::OK) {
            return;
        }
        if (state_ != CodecState::STARTED) {
            inputBufferQueueConsumer_->ReleaseBuffer(&filledInputBuffer);
            return;
        }
        ret = codecPlugin_->QueueInputBuffer(&filledInputBuffer);
        if (ret != Status::OK) {
            inputBufferQueueConsumer_->ReleaseBuffer(&filledInputBuffer);
            return;
        }
        while(true) {
            std::shared_ptr<AVBuffer> emptyOutputBuffer = std::make_shared<AVBuffer>();
            AVBufferConfig avBufferConfig = new AVBufferConfig();
            ret = outputBufferQueueProducer_->RequestBuffer(&emptyOutputBuffer, &avBufferConfig);
            if (ret != Status::OK) {
                return;
            }
            ret = codecPlugin_->QueueOutputBuffer(&emptyOutputBuffer);
            if (ret == Status::NOT_ENOUGH_DATA) {
                continue;
            } else if (ret != Status::OK) {
                outputBufferProducer_->CancelBuffer(&emptyOutputBuffer);
                return;
            } else {
                return;
            }
        }
    }

    void MediaCodec::OnInputBufferDone(const std::shared_ptr<AVBuffer> &inputBuffer) {
        inputBufferQueueConsumer_->ReleaseBuffer(&inputBuffer);
    }

    void MediaCodec::OnOutputBufferDone(const std::shared_ptr<AVBuffer> &outputBuffer) {
        outputBufferQueueProducer_->PushBuffer(&outputBuffer);
    }

    void MediaCodec::OnEvent(const std::shared_ptr<PluginEvent> event) {
    }

} //namespace MEDIA
} //namespace OHOS
