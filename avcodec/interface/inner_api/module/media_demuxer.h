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

#ifndef MEDIA_DEMUXER_H
#define MEDIA_DEMUXER_H

#include <atomic>
#include <string>
#include "foundation/osal/thread/mutex.h"
#include "foundation/osal/thread/task.h"
#include "plugin/common/plugin_types.h"

namespace OHOS {
namespace Media {
using MediaSource = OHOS::Media::Plugin::MediaSource;

class MediaDemuxer {
public:
    explicit MediaDemuxer();

    ~MediaDemuxer() override;

    Plugin::Status SetDataSource(const std::shared_ptr<MediaSource> &source);

    std::shared_ptr<Plugin::Meta> GetGlobalMetaInfo() const;

    std::vector<std::shared_ptr<Plugin::Meta>> GetStreamMetaInfo() const;

    Plugin::Status SelectTrack(int32_t trackId);

    Plugin::Status UnselectTrack(int32_t trackId);

    Plugin::Status SeekTo(int64_t seekTime, Plugin::SeekMode mode, int64_t& realSeekTime);

    Plugin::Status Reset();

    Plugin::Status Start();

    Plugin::Status Stop();

private:
    class DataSourceImpl;

    class PushDataImpl;

    enum class DemuxerState { DEMUXER_STATE_NULL, DEMUXER_STATE_PARSE_HEADER, DEMUXER_STATE_PARSE_FRAME };

    struct MediaMetaData {
        std::vector<std::shared_ptr<Plugin::Meta>> trackMetas;
        std::shared_ptr<Plugin::Meta> globalMeta;
    };

    void InitTypeFinder();

    bool CreatePlugin(std::string pluginName);

    bool InitPlugin(std::string pluginName);

    void ActivatePullMode();

    void ActivatePushMode();

    void MediaTypeFound(std::string pluginName);

    void InitMediaMetaData(const Plugin::MediaInfoHelper& mediaInfo);

    bool IsOffsetValid(int64_t offset) const;

    std::shared_ptr<Plugin::Meta> GetTrackMeta(uint32_t trackId);

    void HandleFrame(const AVBufferPtr& bufferPtr, uint32_t trackId);

    Plugin::Seekable seekable_;
    std::string uri_;
    uint64_t mediaDataSize_;
    std::shared_ptr<TypeFinder> typeFinder_;
    std::shared_ptr<DataPacker> dataPacker_;

    std::string pluginName_;
    std::shared_ptr<PluginBase> plugin_;
    std::atomic<DemuxerState> pluginState_;
    std::shared_ptr<DataSourceImpl> dataSource_;
    std::shared_ptr<MediaSource> dataSource_;
    std::shared_ptr<Source> source_;
    MediaMetaData mediaMetaData_;

    std::function<bool(uint64_t, size_t)> checkRange_;
    std::function<bool(uint64_t, size_t, AVBufferPtr&)> peekRange_;
    std::function<bool(uint64_t, size_t, AVBufferPtr&)> getRange_;
};
} // namespace Media
} // namespace OHOS
#endif // MEDIA_DEMUXER_H