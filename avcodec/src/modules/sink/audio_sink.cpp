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

#include "inner_api/module/audio_sink.h"

#define INPUT_BUFFER_QUEUE_NAME "AudioSinkInputBufferQueue"

namespace OHOS {
namespace Media {

Status AudioSink::Init(std::shared_ptr<Meta>& meta) {
    plugin_ = std::make_shared<Plugin::AudioSinkPlugin>();
    state_ = FilterState::INITIALIZED;
    return Status::OK;
}

std::shared_ptr<AVBufferQueueProducer> AudioSink::GetInputBufferQueue() {
    if (state_ != FilterState::READY) {
        return nullptr;
    }
    return inputBufferQueueProducer_;
}

Status AudioSink::SetParameter(const std::shared_ptr<Meta> parameter) {
    plugin_->SetParameter(parameter);
    return Status::OK;
}

Status AudioSink::GetParameter(std::shared_ptr<Plugin::Meta>& meta) {
    return plugin_->GetParameter(meta);
}

Status AudioSink::Prepare() {
    if (state_ != FilterState::INITIALIZED || state_ != FilterState::CREATED) {
        return Status::IVALID_STATE;
    }
    state_ = FilterState::PREPARING;
    Status ret = Status::OK;
    ret = PrepareInputBufferQueue();
    plugin_->Prepare();
    if (ret != Status::OK) {
        state_ = FilterState::INITIALIZED;
        return ret;
    }
    state_ = FilterState::READY;
    return ret;
}

Status AudioSink::Start() {
    if (state_ != FilterState::READY && state_ != FilterState::PAUSED) {
        return Status::INVALID_STATE;
    }
    Status ret = Status::OK;
    ret = plugin_->Start();
    if (ret != Status::OK) {
        return ret;
    }
    state_ = FilterState::RUNNING;
    return ret;
}

Status AudioSink::Stop() {
    if (state_ != FilterState::RUNNING) {
        return Status::OK;
    }
    Status ret = Status::OK;
    ret = plugin_->Stop();
    if (ret != Status::OK) {
        return ret;
    }
    state_ = FilterState::INITIALIZED;
    return ret;
}

Status AudioSink::Release() {
    if (state_ == FilterState::UNINITIALIZED) {
        return Status::OK;
    }
    ret = plugin_->Release();
    if (ret != Status::OK) {
        return ret;
    }
    state_ = FilterState::UNINITIALIZED;
    return ret;
}

Status AudioSink::SetVolumeToPlugin()
{

    return TranslatePluginStatus();
}
Staut AudioSinkFilter::SetVolume(float volume)
{
    if (plugin_ == nullptr) {
        return ErrorCode::SUCCESS;
    }
    if (volume < 0) {
        return ErrorCode::SUCCESS;
    }
    return plugin_->SetVolume(volume);
}

Status AudioSink::PrepareInputBufferQueue() {
    Status ret = Status::OK;
    std::vector<std::shared_ptr<AVBuffer>> inputBuffers;
    ret = plugin_->GetInputBuffers(&inputBuffers);
    if (ret != Status::OK) {
        return ret;
    }
    if (inputBuffers.size() == 0) {
        int inputBufferSize = 5;
        inputBufferQueue_ = AVBufferQueue::Create(INPUT_BUFFER_QUEUE_NAME, inputBufferSize);
        Meta inputBufferConfig = std::make_shared<Meta>();
        ret = plugin_->GetParameter(inputBufferConfig);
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
    }
    inputBufferQueueProducer_ = inputBufferQueue_->GetProducer();
    inputBufferQueueConsumer_ = inputBufferQueue_->GetConsumer();
    inputBufferQueueConsumer_->SetConsumerListener([this] {ProcessInputBuffer();});
    return ret;
}

void AudioSink::ProcessInputBuffer() {
    Status ret = Status::OK;
    std::shared_ptr<AVBuffer> filledInputBuffer = std::make_shared<AVBuffer>();
    ret = inputBufferQueueConsumer_->AcquireBuffer(&filledInputBuffer);
    if (ret != Status::OK) {
        return;
    }
    if (state_ != FilterState::RUNNING) {
        inputBufferQueueConsumer_->ReleaseBuffer(&filledInputBuffer);
        return;
    }
    ret = plugin_->Write(&filledInputBuffer);
    if (ret != Status::OK) {
        inputBufferQueueConsumer_->ReleaseBuffer(&filledInputBuffer);
        return;
    }
}

} //namespace MEDIA
} //namespace OHOS
