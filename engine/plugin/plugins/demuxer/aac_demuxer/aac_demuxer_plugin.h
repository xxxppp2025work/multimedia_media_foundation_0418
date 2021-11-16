#ifndef AAC_DEMUXER_PLUGIN_H
#define AAC_DEMUXER_PLUGIN_H

#include <memory>
#include <string>
#include <vector>

#include "core/plugin_register.h"
#include "interface/demuxer_plugin.h"
#include "thread/mutex.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif

typedef struct
{
    uint32_t fileSize;
    void *priv;
} AudioDemuxerUserArg;

typedef struct
{
    uint64_t usedInputLength;
    uint8_t  *frameBuffer;
    uint32_t frameLength;
    uint64_t inputNeedOffsetSize;

    uint32_t frameBitrateKbps;
    uint32_t frameSampleRate;
    uint8_t  frameChannels;
    uint8_t  mpegVersion;
    uint8_t  audioLayer;
    uint32_t samplesPerFrame;
} AACDemuxerRst;

namespace OHOS {
namespace Media {
namespace Plugin {
class AACDemuxerPlugin : public DemuxerPlugin {
public:
    explicit AACDemuxerPlugin(std::string name);
    ~AACDemuxerPlugin() override;
    Status Init()    override;
    Status Deinit()  override;
    Status Prepare() override;
    Status Reset()   override;
    Status Start()   override;
    Status Stop()    override;
    bool   IsParameterSupported(Tag tag) override;
    Status GetParameter(Tag tag, ValueType& value) override;
    Status SetParameter(Tag tag, const ValueType& value) override;
    std::shared_ptr<Allocator> GetAllocator() override;
    Status SetCallback(const std::shared_ptr<Callback>& cb) override;

    Status SetDataSource(const std::shared_ptr<DataSource>& source) override;
    Status GetMediaInfo(MediaInfo& mediaInfo) override;
    Status ReadFrame(Buffer& outBuffer, int32_t timeOutMs) override;
    Status SeekTo(int32_t trackId, int64_t timeStampUs, SeekMode mode) override;

    size_t GetTrackCount() override;
    Status SelectTrack(int32_t trackId) override;
    Status UnselectTrack(int32_t trackId) override;
    Status GetSelectedTracks(std::vector<int32_t>& trackIds) override;

private:
    struct IOContext {
        std::shared_ptr<DataSource> dataSource {nullptr};
        int64_t offset {0};
        bool eos {false};
    };

    int getFrameLength(const uint8_t *data);
    int AudioDemuxerAACOpen(AudioDemuxerUserArg *userArg);
    int AudioDemuxerAACClose();
    int AudioDemuxerAACPrepare(const uint8_t *buf, uint32_t len, AACDemuxerRst *rst);
    int AudioDemuxerAACProcess(const uint8_t *buffer, uint32_t bufferLen, AACDemuxerRst *rst);
    int AudioDemuxerAACFreeFrame(uint8_t *frame);

    uint32_t mediaIOSize_;
    AACDemuxerRst aacDemuxerRst_;
    IOContext ioContext_;
    size_t fileSize_;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif // AAC_DEMUXER_PLUGIN_H