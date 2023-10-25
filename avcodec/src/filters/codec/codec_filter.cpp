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

#include "inner_api/filter/codec_filter.h"

namespace OHOS {
namespace Media {
    CodecFilter::CodecFilter()
        supportedInStreams_({STREAMTYPE_ENCODED_AUDIO, STREAMTYPE_ENCODED_VIDEO}),
        supportedOutStreams_({STREAMTYPE_RAW_AUDIO, STREAMTYPE_RAW_VIDEO})
    {
    }

    Status CodecFilter::Init(EventReceiver *receiver, FilterCallback *callback) {
        Filter::Init(receiver, callback);
        return Status::OK;
    }

    Status CodecFilter::SetParameter(const std::shared_ptr<Meta> parameter) {
        return mediaCodec_->SetParameter(parameter);
    }

    Status CodecFilter::SetOutputBufferQueue(std::shared_ptr<AVBufferQueueProducer> bufferQueueProducer) {
        return mediaCodec_->SetOutputBufferQueue();
    }

    Status CodecFilter::GetParameter(std::shared_ptr<Meta> parameter) {
        return mediaCodec_->GetParameter(parameter);
    }

    std::shared_ptr<AVBufferQueueProducer> CodecFilter::GetInputBufferQueue() {
        return mediaCodec_->GetInputBufferQueue();
    }

    sptr<Surface> CodecFilter::GetInputSurface() {
        return mediaCodec_->GetInputSurface();
    }

    Status CodecFilter::Prepare() {
        return mediaCodec_->Prepare();
    }
    
    Status CodecFilter::Start() {
        return mediaCodec_->Start();
    }

    Status CodecFilter::Pause() {
        return mediaCodec_->Stop();
    }

    Status CodecFilter::Resume() {
        return mediaCodec_->Start();
    }

    Status CodecFilter::Stop() {
        return mediaCodec_->Stop();
    }

    Status CodecFilter::Flush() {
        return mediaCodec_->Flush();
    }

    Status CodecFilter::Release() {
        return mediaCodec_->Release();
    }

} //namespace MEDIA
} //namespace OHOS