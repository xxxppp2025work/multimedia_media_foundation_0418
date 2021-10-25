#ifndef MINIMP3_DEMUXER_PLUGIN_H
#define MINIMP3_DEMUXER_PLUGIN_H

#include <memory>
#include <string>
#include <vector>

#include "utils/type_define.h"
#include "core/plugin_register.h"
#include "interface/demuxer_plugin.h"
#include "thread/mutex.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "minimp3_wrapper.h"

#ifdef __cplusplus
}
#endif

typedef Minimp3WrapperMp3dec            Mp3DemuxerHandle;
typedef Minimp3WrapperMp3dSample        Mp3DemuxerSampleAttr;
typedef Minimp3WrapperMp3decFrameInfo   Mp3DemuxerFrameInfo;

typedef enum
{
    AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT = -2,
    AUDIO_DEMUXER_ERROR = -1,
    AUDIO_DEMUXER_SUCCESS = 0,
    AUDIO_DEMUXER_PROCESS_NEED_MORE_DATA,
    AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA,
    AUDIO_DEMUXER_PREPARE_NEED_SEEK,
    AUDIO_DEMUXER_SEEK_NEED_MORE_DATA,
} AudioDemuxerStatus;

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
} AudioDemuxerRst;

typedef struct
{
    Mp3DemuxerHandle mp3DemuxerHandle;
    AudioDemuxerRst  *rst;
    void     *userArg;
    uint32_t internalRemainLen;
    uint32_t fileSize;
    uint32_t bitRate;
    uint32_t sampleRate;
    uint8_t  channelNum;

    uint8_t  id3v2SkipFlag;
    uint32_t id3v2Size;
    uint32_t id3v2Offset;

    uint32_t seekOffset;

    uint8_t mp3SeekFlag;
    uint8_t discardItemCount;

    Mp3DemuxerSampleAttr *preparePcmBuf;
} AudioDemuxerMp3Attr;

namespace OHOS {
namespace Media {
namespace Plugin {
class Minimp3DemuxerPlugin : public DemuxerPlugin {
public:
    Minimp3DemuxerPlugin *g_Plugin;
    explicit Minimp3DemuxerPlugin(std::string name);
    ~Minimp3DemuxerPlugin() override;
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
    Status ReadFrame(Buffer& info, int32_t timeOutMs) override;
    Status SeekTo(int32_t trackId, int64_t timeStampUs, SeekMode mode) override;

    size_t GetTrackCount() override;
    Status SelectTrack(int32_t trackId) override;
    Status UnselectTrack(int32_t trackId) override;
    Status GetSelectedTracks(std::vector<int32_t>& trackIds) override;
    static int  AudioDemuxerMp3IterateCallbackForPrepare(void *userData, const uint8_t *frame, int frameSize, int freeFormatBytes, size_t bufSize, uint64_t offset, Mp3DemuxerFrameInfo *info);
private:
    struct IOContext {
        std::shared_ptr<DataSource> dataSource {nullptr};
        int64_t offset {0};
        bool eos {false};
    };
    void AudioDemuxerMp3IgnoreTailZero( uint8_t *data, uint32_t *dataLen);
    static int  AudioDemuxerMp3IterateCallback(void *userData, const uint8_t *frame, int frameSize, int freeFormatBytes, size_t bufSize, uint64_t offset, Mp3DemuxerFrameInfo *info);
    int  AudioDemuxerMp3ProbeDecodeCheck(Mp3DemuxerFrameInfo *info);

    void AudioDemuxerMp3Open(AudioDemuxerUserArg *userArg);
    int  AudioDemuxerMp3Close();
    size_t AudioDemuxerMp3GetId3v2Size(const uint8_t *buf, size_t bufSize);
    int AudioDemuxerMp3Prepare(uint8_t *buf, uint32_t len);
    int AudioDemuxerMp3Process(uint8_t *buf, uint32_t len);
    int AudioDemuxerMp3FreeFrame(uint8_t *frame);
    int AudioDemuxerMp3Seek( uint32_t pos, uint8_t *buf, uint32_t len, AudioDemuxerRst *rst);
    int AudioDemuxerMp3GetSeekPosition(uint32_t targetTtimeS, uint64_t *pos);

    int mediaIOSize_;
    uint8_t *mediaIOBuf_;
    uint8_t *readFrameBuf_;
    IOContext           ioContext_;
    AudioDemuxerRst     mp3DemuxerRst_;
    Minimp3DemuxerOp    minimp3DemuxerImpl_;
    AudioDemuxerMp3Attr mp3DemuxerAttr_;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif // MINIMP3_DEMUXER_PLUGIN_H