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

#include <inner_api/filter/codec_filter.h>

namespace OHOS {
namespace Media {
namespace Pipeline {
class CodecFilterLinkCallback : public FilterLinkCallback {
public:
    CodecFilterLinkCallback(std::shared_ptr<CodecFilter> codecFilter) {
        codecFilter_ = codecFilter;
    }

    void OnLinkedResult(std::shared_ptr<AVBufferQueueProducer> &queue, std::shared_ptr<Meta> &meta) {
        codecFilter_->OnLinkedResult(queue, meta);
    }

    void OnUnlinkedResult(std::shared_ptr<Meta> &meta) {
        codecFilter_->OnUnlinkedResult(meta);
    }

    void OnUpdatedResult(std::shared_ptr<Meta> &meta) {
        codecFilter_->OnUpdatedResult(meta);
    }
private:
    std::shared_ptr<CodecFilter> codecFilter_;
};

class AVBufferFilledListener : public IAVBufferFilledListener {
public:
    AVBufferFilledListener(std::shared_ptr<CodecFilter> codecFilter) {
        codecFilter_ = codecFilter;
    }

    void OnBufferFilled(std::shared_ptr<AVBuffer> &avBuffer) {
        codecFilter_->OnBufferFilled(avBuffer);
    }

private:
    std::shared_ptr<CodecFilter> codecFilter_;

};

    void CodecFilter::Init(const std::shared_ptr<EventReceiver> &receiver, const std::shared_ptr<FilterCallback> &callback) {
        eventReceiver_ = receiver;
        filterCallback_ = callback;
    }

    sptr<Surface> CodecFilter::GetInputSurface() {
        return mediaCodec_->GetInputSurface();
    }

    Status CodecFilter::Prepare() {
        switch (filterType_) {
            case FilterType::FILTERTYPE_AENC:
                filterCallback_->OnCallback(shared_from_this(), FilterCallBackCommand::NEXT_FILTER_NEEDED,
                                            StreamType::STREAMTYPE_ENCODED_AUDIO);
                break;
            case FilterType::FILTERTYPE_ADEC:
                filterCallback_->OnCallback(shared_from_this(), FilterCallBackCommand::NEXT_FILTER_NEEDED,
                                            StreamType::STREAMTYPE_RAW_AUDIO);
                break;
            case FilterType::FILTERTYPE_VENC:
                filterCallback_->OnCallback(shared_from_this(), FilterCallBackCommand::NEXT_FILTER_NEEDED,
                                            StreamType::STREAMTYPE_ENCODED_VIDEO);
                break;
            case FilterType::FILTERTYPE_VDEC:
                filterCallback_->OnCallback(shared_from_this(), FilterCallBackCommand::NEXT_FILTER_NEEDED,
                                            StreamType::STREAMTYPE_RAW_VIDEO);
                break;
            default:
                break;
        }
        return Status::OK;
    }

    Status CodecFilter::Start() {
        return mediaCodec_->Start();
    }

    Status CodecFilter::Pause() {
        latestPausedTime_ = latestBufferTime_;
        return mediaCodec_->Stop();
    }

    Status CodecFilter::Resume() {
        refreshTotalPauseTime_ = true;
        return mediaCodec_->Start();
    }

    Status CodecFilter::Stop() {
        latestBufferTime_ = TIME_NONE;
        latestPausedTime_ = TIME_NONE;
        totalPausedTime_ = 0;
        refreshTotalPauseTime_ = false;
        return mediaCodec_->Stop();
    }

    Status CodecFilter::Flush() {
        return mediaCodec_->Flush();
    }

    Status CodecFilter::Release() {
        return mediaCodec_->Release();
    }

    void CodecFilter::SetParameter(const std::shared_ptr<Meta> &parameter) {
        mediaCodec_->SetParameter(parameter);
    }

    void CodecFilter::GetParameter(std::shared_ptr<Meta> &parameter) {
    }

    Status CodecFilter::LinkNext(std::shared_ptr<Filter> &nextFilter, StreamType outType) {
        std::shared_ptr<Meta> meta = std::make_shared<Meta>();
        switch (nextFilter->GetFilterType()) {
            case FilterType::FILTERTYPE_MUXER:
                if (filterType_ == FilterType::FILTERTYPE_AENC) {

                } else {

                }
                break;
            case FilterType::FILTERTYPE_ASINK:
                break;
            case FilterType::FILTERTYPE_FSINK:
                break;
            default:
                break;
        }
        std::shared_ptr<FilterLinkCallback> filterLinkCallback = std::make_shared<CodecFilterLinkCallback>(shared_from_this());
        nextFilter->OnLinked(outType, meta, filterLinkCallback);
        nextFilter->Prepare();
    }

    Status CodecFilter::UpdateNext(std::shared_ptr<Filter> &nextFilter, StreamType outType) {
        return Status::OK;
    }

    Status CodecFilter::UnLinkNext(std::shared_ptr<Filter> &nextFilter, StreamType outType) {
        return Status::OK;
    }

    FilterType CodecFilter::GetFilterType() {
        return filterType_;
    }

    Status CodecFilter::OnLinked(StreamType inType, std::shared_ptr<Meta> &meta, std::shared_ptr<FilterLinkCallback> &callback) {
        onLinkedResultCallback_ = callback;
        return Status::OK;
    }

    Status CodecFilter::OnUpdated(StreamType inType, std::shared_ptr<Meta> &meta,
                                  std::shared_ptr<FilterLinkCallback> &callback) {
        return Status::OK;
    }

    Status CodecFilter::OnUnlinked(StreamType inType, std::shared_ptr<FilterLinkCallback> &callback) {
        return Status::OK;
    }

    void CodecFilter::SetOutputBufferQueue(std::shared_ptr<AVBufferQueueProducer> &outputBufferQueue) {
        mediaCodec_->SetOutputBufferQueue(outputBufferQueue);
    }

    std::shared_ptr<AVBufferQueueProducer> CodecFilter::GetInputBufferQueue() {
        inputBufferQueueProducer_ = mediaCodec_->GetInputBufferQueue();
        std::shared_ptr<IAVBufferFilledListener> listener = std::make_shared<AVBufferFilledListener>(shared_from_this());
        inputBufferQueueProducer_->SetBufferFilledListener(listener);
        return inputBufferQueueProducer_;
    }

    void CodecFilter::OnLinkedResult(std::shared_ptr<AVBufferQueueProducer> &outputBufferQueue, std::shared_ptr<Meta> &meta) {
        SetOutputBufferQueue(outputBufferQueue);
        mediaCodec_->Prepare();
        onLinkedResultCallback_->OnLinkedResult(mediaCodec_->GetInputBufferQueue(), meta);
    }

    void CodecFilter::OnUpdatedResult(std::shared_ptr<Meta> &meta) {
    }

    void CodecFilter::OnUnlinkedResult(std::shared_ptr<Meta> &meta) {
    }

    void CodecFilter::OnBufferFilled(std::shared_ptr<AVBuffer> &inputBuffer) {
//        latestBufferTime_ = bufferPtr->pts;
        if (refreshTotalPauseTime_) {
            if (latestPausedTime_ != TIME_NONE && latestBufferTime_ > latestPausedTime_) {
                totalPausedTime_ += latestBufferTime_ - latestPausedTime_;
            }
            refreshTotalPauseTime_ = false;
        }
//        bufferPtr->pts -= totalPausedTime_;
    }

} //namespace Pipeline
} //namespace MEDIA
} //namespace OHOS