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

#ifndef HISTREAMER_AVDEMUXER_PLUGIN_H
#define HISTREAMER_AVDEMUXER_PLUGIN_H
#include <memory>
#include <string>
#include <vector>
#include "foundation/osal/thread/mutex.h"
#include "plugin/interface/demuxer_plugin.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "libavformat/avformat.h"
#include "libavcodec/avcodec.h"
#ifdef __cplusplus
}
#endif

namespace OHOS::MediaAVCodec{
    class AVSource;
    class AVDemuxer;
    class Format;
}

namespace OHOS {
namespace Media {
namespace Plugin {
class AVDemuxerPlugin : public DemuxerPlugin {
public:
    explicit AVDemuxerPlugin(std::string name);
    ~AVDemuxerPlugin() override;

    Status Init() override;
    Status Deinit() override;
    Status Prepare() override;
    Status Reset() override;
    Status GetParameter(Tag tag, ValueType& value) override;
    Status SetParameter(Tag tag, const ValueType& value) override;
    std::shared_ptr<Allocator> GetAllocator() override;
    Status SetCallback(Callback* cb) override;

    Status SetDataSource(const std::shared_ptr<DataSource>& source) override;
    Status SetUri(const std::string &uri) override;
    Status GetMediaInfo(MediaInfo& mediaInfo) override;
    size_t GetTrackCount() override;
    Status SelectTrack(int32_t trackId) override;
    Status UnselectTrack(int32_t trackId) override;
    Status GetSelectedTracks(std::vector<int32_t>& trackIds) override;
    Status ReadFrame(Buffer& info, int32_t timeOutMs) override;
    Status SeekTo(int32_t trackId, int64_t seekTime, SeekMode mode, int64_t& realSeekTime) override;

private:
    class DemuxerPluginAllocator : public Allocator {
    public:
        DemuxerPluginAllocator() = default;
        ~DemuxerPluginAllocator() override = default;
        void* Alloc(size_t size) override;
        void Free(void* ptr) override; // NOLINT: void*
    };

    struct IOContext {
        std::shared_ptr<DataSource> dataSource {nullptr};
        int64_t offset {0};
        bool eos {false};
    };

    bool IsSelectedTrack(int32_t trackId);

    void SaveSourceFormatToMetaInfo(MediaAVCodec::Format &sourceFormat, Meta &meta);

    bool ParseMediaData();

    //VideoBitStreamFormat vdBitStreamFormat_ {VideoBitStreamFormat::UNKNOWN};
    //std::shared_ptr<AVBSFContext> avbsfContext_ {nullptr};
    double playbackSpeed_ {1.0};
    Seekable seekable_;
    //IOContext ioContext_;
    Callback* callback_ {};
    std::shared_ptr<MediaAVCodec::AVDemuxer> demuxer_;
    //std::shared_ptr<AVFormatContext> formatContext_;
    std::shared_ptr<Allocator> allocator_;
    std::unique_ptr<MediaInfo> mediaInfo_;
    std::vector<int32_t> selectedTrackIds_;
    OSAL::Mutex mutex_ {};
    std::string uri_;
    bool videoIsEnd = false;
    bool audioIsEnd = false;
    bool isReadVideo = false;
    size_t audioTrackIndex = 0;
    size_t videoTrackIndex = 1;
    int32_t videoWidth = 1024;
    int32_t videoHeight = 1024;
    std::shared_ptr<MediaAVCodec::AVSource> avsource_ = nullptr;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS


#endif //HISTREAMER_AVDEMUXER_PLUGIN_H
