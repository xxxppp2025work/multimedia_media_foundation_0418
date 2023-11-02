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

#ifndef MEDIA_SOURCE_H
#define MEDIA_SOURCE_H

#include <memory>
#include <string>

#include "inner_api/osal/task/task.h"
#include "osal/utils/util.h"
#include "inner_api/common/media_source.h"
#include "inner_api/buffer/avbuffer.h"
#include "inner_api/buffer/avbuffer_queue_producer.h"
#include "inner_api/plugin/plugin_info.h"
#include "inner_api/plugin/plugin_base.h"
#include "inner_api/plugin/plugin_manager.h"
#include "interface/plugin/demuxer_plugin.h"
#include "inner_api/plugin/plugin_event.h"
#include "plugin/source_plugin.h"

namespace OHOS {
namespace Media {
using SourceType = OHOS::Media::Plugin::SourceType;
using MediaSource = OHOS::Media::Plugin::MediaSource;

class CallbackImpl : public Plugin::Callback {
public:
    void OnEvent(const Plugin::PluginEvent &event) override
    {
        callbackWrap_->OnEvent(event);
    }

    void SetCallbackWrap(Callback* callbackWrap)
    {
        callbackWrap_ = callbackWrap;
    }

private:
    Callback* callbackWrap_ {nullptr};
};

class Source : public Plugin::Callback {
public:
    explicit Source();
    ~Source() override;

    Status PullData(const std::string& outPort, uint64_t offset, size_t size, std::shared_ptr<AVBuffer>& data);
    virtual Status SetSource(const std::shared_ptr<MediaSource>& source);
    Status Prepare();
    Status Start();
    Status Stop();

    Plugin::Seekable GetSeekable() const;

    Status GetSize(uint64_t &fileSize);

    void OnEvent(const Plugin::PluginEvent &event);

private:
    void ActivateMode();
    Status InitPlugin(const std::shared_ptr<MediaSource>& source);
    static std::string GetUriSuffix(const std::string& uri);
    void ReadLoop();
    bool GetProtocolByUri();
    bool ParseProtocol(const std::shared_ptr<MediaSource>& source);
    Status CreatePlugin(const std::shared_ptr<Plugin::PluginInfo>& info, const std::string& name,
                           Plugin::PluginManager& manager);
    Status FindPlugin(const std::shared_ptr<MediaSource>& source);

    void ClearData();

    std::shared_ptr<Task> taskPtr_;
    std::string protocol_;
    std::string uri_;
    Plugin::Seekable seekable_;
    uint64_t position_;
    int64_t mediaOffset_ {0}; // offset used in push mode

    std::shared_ptr<Plugin::SourcePlugin> plugin_;

    std::shared_ptr<AVBufferQueueProducer> pluginAllocator_;

    std::shared_ptr<Plugin::PluginInfo> pluginInfo_{};
};
} // namespace Media
} // namespace OHOS

#endif