#if 1
#ifndef HISTREAMER_MINIMP3_DECODER_PLUGIN_H
#define HISTREAMER_MINIMP3_DECODER_PLUGIN_H

#include <functional>
#include <map>
#include "utils/blocking_queue.h"
#include "plugin/interface/codec_plugin.h"
#include "plugin/common/plugin_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "minimp3_wrapper.h"

#ifdef __cplusplus
};
#endif

typedef Minimp3WrapperMp3dec            Mp3DecoderHandle;
typedef Minimp3WrapperMp3dSample        Mp3DecoderSample;

#define MP3_MAX_SAMPLES_PER_FRAME (1152 * 2)

typedef struct
{
    uint32_t usedInputLength;
    uint8_t *packetBuffer;
    uint32_t packetLength;
} AudioDecoderRst;

typedef struct
{
    Mp3DecoderHandle  mp3DecoderHandle;
    Mp3DecoderSample *pcm;
    AudioDecoderRst  *rst;
    void *userData;
} AudioDecoderMp3Attr;

namespace OHOS {
namespace Media {
namespace Plugin {
class Minimp3DecoderPlugin : public CodecPlugin {
public:
    explicit Minimp3DecoderPlugin(std::string name);

    ~Minimp3DecoderPlugin() override;

    Status Init() override;

    Status Deinit() override;

    Status Prepare() override;

    Status Reset() override;

    Status Start() override;

    Status Stop() override;

    bool IsParameterSupported(Tag tag) override;

    Status GetParameter(Tag tag, ValueType& value) override;

    Status SetParameter(Tag tag, const ValueType& value) override;

    std::shared_ptr<Allocator> GetAllocator() override;

    Status SetCallback(const std::shared_ptr<Callback>& cb) override;

    Status SendDataFromBufferLocked(const std::shared_ptr<Buffer>& inputBuffer);

    Status SendDataFromBuffer(const std::shared_ptr<Buffer>& inputBuffer);

    bool ReceiveBuffer(Status& status);

    Status QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs) override;

    Status QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs) override;

    Status Flush() override;

    Status SetDataCallback(const std::weak_ptr<DataCallback>& dataCallback) override;

    void NotifyInputBufferDone(const std::shared_ptr<Buffer>& input);

    void NotifyOutputBufferDone(const std::shared_ptr<Buffer>& output);

private:

    void AudioDecoderMp3Open(void *userData);

    int  AudioDecoderMp3Close();

    int  AudioDecoderMp3Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer);

    int  AudioDecoderMp3FreePacket(uint8_t *packet);

    AudioDecoderMp3Attr mp3DecoderAttr_;
    Minimp3DemuxerOp    minimp3DecoderImpl_;
    std::map<Tag, ValueType> mp3Parameter_ {};
    State state_ {State::CREATED};
    std::weak_ptr<DataCallback> dataCb_ {};
    OHOS::Media::BlockingQueue<std::shared_ptr<Buffer>> outBufferQ_;
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif // HISTREAMER_MINIMP3_DECODER_PLUGIN_H

#endif
