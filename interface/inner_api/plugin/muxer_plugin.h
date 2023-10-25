/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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

#ifndef MUXER_PLUGIN_H
#define MUXER_PLUGIN_H

#include "plugin_base.h"
#include "data_sink.h"
#include "meta.h"
#include "avbuffer.h"

namespace OHOS {
namespace Media {
namespace Plugin {
class MuxerPlugin : public PluginBase {
public:
    explicit MuxerPlugin(std::string &&name) : PluginBase(std::move(name)) {}
    virtual Status SetDataSink(const std::shared_ptr<DataSink> &dataSink) = 0;
    virtual Status SetParameter(const std::shared_ptr<Meta> &param) = 0;
    virtual Status AddTrack(int32_t &trackIndex, const std::shared_ptr<Meta> &trackDesc) = 0;
    virtual Status Start() = 0;
    virtual Status WriteSample(uint32_t trackIndex, const std::shared_ptr<AVBuffer> &sample) = 0;
    virtual Status Stop() = 0;
    virtual Status Reset() = 0;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif