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

#ifndef MEDIA_PIPELINE_DEMUXER_FILTER_H
#define MEDIA_PIPELINE_DEMUXER_FILTER_H

#include <atomic>
#include <string>
#include "inner_api/osal/task/mutex.h"
#include "inner_api/osal/task/task.h"
#include "pipeline/core/filter_base.h"
#include "inner_api/module/media_demuxer.h"
#include "inner_api/meta/meta.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
class DemuxerFilter : public FilterBase {
public:
    explicit DemuxerFilter(std::string name);

    ~DemuxerFilter() override;

    void Init(EventReceiver* receiver, FilterCallback* callback) override;

    Plugin::Status Prepare() override;

    Plugin::Status Start() override;

    Plugin::Status Stop() override;

    Plugin::Status Pause() override;

    void FlushStart() override;

    void FlushEnd() override;

    Plugin::Status SetParameter(std::shared_ptr<Plugin::Meta> meta) override;

    Plugin::Status GetParameter(std::shared_ptr<Plugin::Meta> meta) override;

    /**
     *
     * @param inPort
     * @param buffer
     * @param offset always ignore this parameter
     * @return
     */
    Plugin::Status PushData(const std::string& inPort, const MediaAVCodec::AVBuffer& buffer, int64_t offset) override;

    bool Configure(const std::string& inPort, const std::shared_ptr<const Plugin::Meta>& upstreamMeta,
        Plugin::Meta& upstreamParams, Plugin::Meta& downstreamParams) override;

    Plugin::Status SeekTo(int64_t seekTime, Plugin::SeekMode mode, int64_t& realSeekTime);

    std::vector<std::shared_ptr<Plugin::Meta>> GetStreamMetaInfo() const;

    std::shared_ptr<Plugin::Meta> GetGlobalMetaInfo() const;

    void StopTask(bool force);

private:
    enum class DemuxerState { DEMUXER_STATE_NULL, DEMUXER_STATE_PARSE_HEADER, DEMUXER_STATE_PARSE_FRAME };

    struct MediaMetaData {
        std::vector<std::shared_ptr<Plugin::Meta>> trackMetas;
        std::shared_ptr<Plugin::Meta> globalMeta;
    };

    void Reset();

    void InitMediaMetaData(const Plugin::MediaInfoHelper& mediaInfo);

    bool IsOffsetValid(int64_t offset) const;

    bool PrepareStreams(const Plugin::MediaInfoHelper& mediaInfo);

    void SendEventEos();

    void NegotiateDownstream();

    void UpdateStreamMeta(std::shared_ptr<Plugin::Meta>& streamMeta,
        Plugin::Capability& negotiatedCap, Plugin::Meta& downstreamParams);

    void DemuxerLoop();

    void ReportVideoSize(const Plugin::MediaInfoHelper& mediaInfo);

    Plugin::Seekable seekable_;
    std::string uri_;
    uint64_t mediaDataSize_;
    std::shared_ptr<OSAL::Task> task_;

    MediaMetaData mediaMetaData_;
    std::shared_ptr<MediaDemuxer> demuxer_;
};
} // namespace Pipeline
} // namespace Media
} // namespace OHOS

#endif // MEDIA_PIPELINE_DEMUXER_FILTER_H