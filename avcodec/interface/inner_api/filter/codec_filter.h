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

#ifndef FILTERS_CODEC_FILTER_H
#define FILTERS_CODEC_FILTER_H

#include "inner_api/module/media_codec.h"

namespace OHOS {
namespace Media {

class CodecFilter : public FilterBase {
public:
    Status Init(EventReceiver *receiver, FilterCallback *callback) override;

    Status SetParameter(const std::shared_ptr<Meta> parameter) override;

    Status SetOutputBufferQueue(std::shared_ptr<AVBufferQueueProducer> bufferQueueProducer) override;

    Status GetParameter(std::shared_ptr<Meta> parameter) override;

    std::shared_ptr<AVBufferQueueProducer> GetInputBufferQueue() override;

    sptr<Surface> GetInputSurface() override;

    Status Prepare() override;

    Status Start() override;

    Status Pause() override;

    Status Resume() override;

    Status Stop() override;

    Status Flush() override;

    Status Release() override;

private:
    std::shared_ptr<MediaCodec> mediaCodec_;
};

} //namespace MEDIA
} //namespace OHOS
#endif // FILTERS_CODEC_FILTER_H
