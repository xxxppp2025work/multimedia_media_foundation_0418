#define LOG_TAG "Minimp3DemuxerPlugin"

#define MP3_MAX_SAMPLES_PER_FRAME (1152 * 2)
#define MP3_SEEK_DISCARD_ITEMS    (2)
#define ID3_DETECT_SIZE 10

#include "minimp3_demuxer_plugin.h"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <new>
#include "core/plugin_manager.h"
#include "foundation/log.h"
#include "utils/memory_helper.h"
#include "osal/thread/scoped_lock.h"
#include "plugin/common/plugin_buffer.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace {

int Sniff(const std::string& name, std::shared_ptr<DataSource> dataSource);
Status RegisterPlugins(const std::shared_ptr<Register>& reg);
void UpdatePluginDefinition(CodecPluginDef& definition);

}

Minimp3DemuxerPlugin::Minimp3DemuxerPlugin(std::string name)
        : DemuxerPlugin(std::move(name)),
          ioContext_(),
          mediaIOBuf_(nullptr),
          mediaIOSize_(12 * 1024),
          readFrameBuf_(nullptr)
{
    memset(&mp3DemuxerAttr_, 0, sizeof(AudioDemuxerMp3Attr));
    memset(&mp3DemuxerRst_,  0, sizeof(AudioDemuxerRst));
    MEDIA_LOG_I("Minimp3DemuxerPlugin, plugin name: %s", pluginName_.c_str());
}

Minimp3DemuxerPlugin::~Minimp3DemuxerPlugin()
{
    MEDIA_LOG_I("~Minimp3DemuxerPlugin");
}

Status Minimp3DemuxerPlugin::SetDataSource(const std::shared_ptr<DataSource>& source)
{
    ioContext_.dataSource = source;
    return Status::OK;
}

Status Minimp3DemuxerPlugin::GetMediaInfo(MediaInfo& mediaInfo)
{
    int status = -1;
    auto buffer = std::make_shared<Buffer>();
    auto bufData = buffer->AllocMemory(nullptr, mediaIOSize_);
    int processLoop = 1;
    while(processLoop) {
        auto result = ioContext_.dataSource->ReadAt(ioContext_.offset, buffer, static_cast<size_t>(mediaIOSize_));
        int realReadLen = bufData->Read(mediaIOBuf_, mediaIOSize_);
        status = AudioDemuxerMp3Prepare(mediaIOBuf_, realReadLen);
        switch(status) {
            case AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA:
                ioContext_.offset = mp3DemuxerRst_.usedInputLength;
                processLoop = 1;
                break;
            case AUDIO_DEMUXER_SUCCESS:
                ioContext_.offset = mp3DemuxerRst_.usedInputLength;

                mediaInfo.tracks.resize(1);
                mediaInfo.tracks[0].insert({Tag::AUDIO_SAMPLE_RATE,         (uint32_t)mp3DemuxerRst_.frameSampleRate}   );
                mediaInfo.tracks[0].insert({Tag::MEDIA_BITRATE,             (uint32_t)mp3DemuxerRst_.frameBitrateKbps}  );
                mediaInfo.tracks[0].insert({Tag::AUDIO_CHANNELS,            (uint32_t)mp3DemuxerRst_.frameChannels}     );
                mediaInfo.tracks[0].insert({Tag::STREAM_INDEX,              (uint32_t)0}                                );
                mediaInfo.tracks[0].insert({Tag::MIME,                      std::string(MEDIA_MIME_AUDIO_MPEG)}         );
                mediaInfo.tracks[0].insert({Tag::AUDIO_MPEG_VERSION,        static_cast<uint32_t>(1)}                   );
                mediaInfo.tracks[0].insert({Tag::AUDIO_MPEG_LAYER,          static_cast<uint32_t>(3)}                   ); // 3
                mediaInfo.tracks[0].insert({Tag::AUDIO_CHANNEL_LAYOUT,      AudioChannelLayout::MONO}                   );
                mediaInfo.tracks[0].insert({Tag::AUDIO_SAMPLE_FORMAT,       AudioSampleFormat::S16}                     );
                mediaInfo.tracks[0].insert({Tag::AUDIO_SAMPLE_PRE_FRAME,    static_cast<uint32_t>(1152)}                );

                processLoop = 0;
                break;
            case AUDIO_DEMUXER_ERROR:
                // MEDIA_LOG_I("AUDIO_DEMUXER_ERROR");
            case AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT:
            default:
                processLoop = 0;
                free(mediaIOBuf_);
                mediaIOBuf_ = nullptr;
                MEDIA_LOG_I("AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT %d", status);
                return Status::ERROR_UNKNOWN;
        }
    }
    free(mediaIOBuf_);
    mediaIOBuf_ = nullptr;
    return Status::OK;
}

Status Minimp3DemuxerPlugin::ReadFrame(Buffer& info, int32_t timeOutMs)
{
    int  status  = -1;
    auto buffer  = std::make_shared<Buffer>();
    auto bufData = buffer->AllocMemory(nullptr, mediaIOSize_);
    auto result  = ioContext_.dataSource->ReadAt(ioContext_.offset, buffer, static_cast<size_t>(mediaIOSize_));
    if (result != Status::OK) {
        ioContext_.eos = true;
        ioContext_.offset = 0;
        return result;
    }
    int realReadLen = bufData->Read(readFrameBuf_, mediaIOSize_);
    status = AudioDemuxerMp3Process(readFrameBuf_, realReadLen);
    auto mp3FrameData = info.AllocMemory(nullptr, mp3DemuxerRst_.frameLength);
    switch(status) {
        case AUDIO_DEMUXER_SUCCESS:
            ioContext_.offset = mp3DemuxerRst_.usedInputLength;
            mp3FrameData->Write(mp3DemuxerRst_.frameBuffer, mp3DemuxerRst_.frameLength);
            if (mp3DemuxerRst_.frameBuffer) {
                free(mp3DemuxerRst_.frameBuffer);
                mp3DemuxerRst_.frameBuffer = nullptr;
            }
            break;
        case AUDIO_DEMUXER_ERROR:
        default:
            if (mp3DemuxerRst_.frameBuffer) {
                free(mp3DemuxerRst_.frameBuffer);
                mp3DemuxerRst_.frameBuffer = nullptr;
            }
            return Status::ERROR_UNKNOWN;
    }
    return Status::OK;
}

Status Minimp3DemuxerPlugin::SeekTo(int32_t trackId, int64_t timeStampUs, SeekMode mode)
{
    uint64_t pos = 0;
    uint32_t targetTtimeS = (uint32_t)(timeStampUs / 1000);
    AudioDemuxerMp3GetSeekPosition(targetTtimeS, &pos);
    mp3DemuxerRst_.usedInputLength = pos;

    return Status::OK;
}

Status Minimp3DemuxerPlugin::Init()
{
    mediaIOBuf_ = (uint8_t*)malloc(mediaIOSize_);
    if (mediaIOBuf_ == nullptr) {
        goto error_exit;
    }
    readFrameBuf_ = (uint8_t*)malloc(mediaIOSize_);
    if (readFrameBuf_ == nullptr) {
        goto error_exit;
    }

    minimp3DemuxerImpl_ = Minimp3GetOpt();
    AudioDemuxerMp3Open(nullptr);
    return  Status::OK;

error_exit:

    if (mediaIOBuf_) {
        free(mediaIOBuf_);
        mediaIOBuf_ = nullptr;
    }
    if (readFrameBuf_) {
        free(readFrameBuf_);
        readFrameBuf_ = nullptr;
    }
    return Status::ERROR_NO_MEMORY;
}

Status Minimp3DemuxerPlugin::Deinit()
{
    if (mediaIOBuf_) {
        free(mediaIOBuf_);
        mediaIOBuf_ = NULL;
    }

    if (readFrameBuf_) {
        free(readFrameBuf_);
        readFrameBuf_ = NULL;
    }

    return Status::OK;
}

Status Minimp3DemuxerPlugin::Prepare()
{
    return Status::OK;
}

Status Minimp3DemuxerPlugin::Reset()
{
    ioContext_.eos = false;
    ioContext_.dataSource.reset();
    ioContext_.offset = 0;
    return Status::OK;
}

Status Minimp3DemuxerPlugin::Start()
{
    return Status::OK;
}

Status Minimp3DemuxerPlugin::Stop()
{
    return Status::OK;
}

bool Minimp3DemuxerPlugin::IsParameterSupported(Tag tag)
{
    return false;
}

Status Minimp3DemuxerPlugin::GetParameter(Tag tag, ValueType &value)
{
    return Status::ERROR_UNIMPLEMENTED;
}

Status Minimp3DemuxerPlugin::SetParameter(Tag tag, const ValueType &value)
{
    return Status::ERROR_UNIMPLEMENTED;
}

std::shared_ptr<Allocator> Minimp3DemuxerPlugin::GetAllocator()
{
    return nullptr;
}

Status Minimp3DemuxerPlugin::SetCallback(const std::shared_ptr<Callback>& cb)
{
    return Status::OK;
}

size_t Minimp3DemuxerPlugin::GetTrackCount()
{
    return 0;
}
Status Minimp3DemuxerPlugin::SelectTrack(int32_t trackId)
{
    return Status::OK;
}
Status Minimp3DemuxerPlugin::UnselectTrack(int32_t trackId)
{
    return Status::OK;
}
Status Minimp3DemuxerPlugin::GetSelectedTracks(std::vector<int32_t>& trackIds)
{
    return Status::OK;
}

void Minimp3DemuxerPlugin::AudioDemuxerMp3IgnoreTailZero(uint8_t *data, uint32_t *dataLen)
{
    if ((data == NULL) || (dataLen == NULL) || (*dataLen == 0)) {
        return;
    }

    uint32_t len = *dataLen;
    uint8_t  *ptr = data + len - 1;

    do {
        if (*ptr == 0) {
            ptr--;
            len--;
        } else {
            break;
        }
    } while (len);

    *dataLen = len;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3IterateCallback(void *userData, const uint8_t *frame, int frameSize, int freeFormatBytes, size_t bufSize, uint64_t offset, Mp3DemuxerFrameInfo *info)
{
    AudioDemuxerMp3Attr *mp3Demuxer = (AudioDemuxerMp3Attr *)userData;
    AudioDemuxerRst *rst = mp3Demuxer->rst;
    uint64_t usedInputLength = 0;

    if (mp3Demuxer->internalRemainLen >= frameSize) {
        usedInputLength = offset + frameSize;
    } else {
        usedInputLength = offset;
    }

    if (frameSize == 0) {
        rst->usedInputLength = 0;
        rst->frameBuffer = NULL;
        rst->frameLength = 0;
        return 0;
    }

    if (frameSize >= 16 * 1024) {
        return AUDIO_DEMUXER_ERROR;
    }

    uint8_t *rstFrame = (uint8_t *)calloc(frameSize, sizeof(uint8_t));
    if (!rstFrame) {
        return AUDIO_DEMUXER_ERROR;
    }

    memcpy(rstFrame, frame, frameSize);
    rst->frameBuffer = rstFrame;
    rst->frameLength = frameSize;
    rst->frameBitrateKbps = info->bitrate_kbps;
    rst->frameChannels    = info->channels;
    rst->frameSampleRate  = info->hz;
    rst->usedInputLength += usedInputLength;
    return 1;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3ProbeDecodeCheck(Mp3DemuxerFrameInfo *info)
{
    if (!info) {
        return -1;
    }

    if (!(info->layer == 1 || info->layer == 2 || info->layer == 3)) {
        return -1;
    }

    if (!(info->bitrate_kbps == 8   || info->bitrate_kbps == 16  || info->bitrate_kbps == 24  || info->bitrate_kbps == 32  ||
          info->bitrate_kbps == 40  || info->bitrate_kbps == 48  || info->bitrate_kbps == 56  || info->bitrate_kbps == 64  ||
          info->bitrate_kbps == 80  || info->bitrate_kbps == 96  || info->bitrate_kbps == 112 || info->bitrate_kbps == 128 ||
          info->bitrate_kbps == 144 || info->bitrate_kbps == 160 || info->bitrate_kbps == 176 || info->bitrate_kbps == 192 ||
          info->bitrate_kbps == 224 || info->bitrate_kbps == 256 || info->bitrate_kbps == 288 || info->bitrate_kbps == 320 ||
          info->bitrate_kbps == 352 || info->bitrate_kbps == 384 || info->bitrate_kbps == 416 || info->bitrate_kbps == 448)) {
        return -1;
    }

    if (!(info->hz == 8000  || info->hz == 11025 || info->hz == 12000 ||
          info->hz == 16000 || info->hz == 22050 || info->hz == 24000 ||
          info->hz == 32000 || info->hz == 44100 || info->hz == 48000)) {
        return -1;
    }
    return 0;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3IterateCallbackForPrepare(void *userData, const uint8_t *frame, int frameSize, int freeFormatBytes, size_t bufSize,
                                                                   uint64_t offset, Mp3DemuxerFrameInfo *info)
{
    int sampleCount = 0;
    Mp3DemuxerFrameInfo frameInfo;

    AudioDemuxerMp3Attr *mp3Demuxer = (AudioDemuxerMp3Attr *) userData;
    AudioDemuxerRst *rst  = mp3Demuxer->rst;
    rst->frameBitrateKbps = info->bitrate_kbps;
    rst->frameChannels    = info->channels;
    rst->frameSampleRate  = info->hz;

    return 1;
}

void Minimp3DemuxerPlugin::AudioDemuxerMp3Open(AudioDemuxerUserArg *userArg)
{
    AudioDemuxerUserArg *arg = userArg;
    mp3DemuxerAttr_.userArg  = userArg;
    minimp3DemuxerImpl_.init(&mp3DemuxerAttr_.mp3DemuxerHandle);
    return;
}

int  Minimp3DemuxerPlugin::AudioDemuxerMp3Close()
{
    if (mp3DemuxerAttr_.rst) {
        free(mp3DemuxerAttr_.rst);
    }
    return 0;
}

size_t Minimp3DemuxerPlugin::AudioDemuxerMp3GetId3v2Size(const uint8_t *buf, size_t bufSize)
{
    if (bufSize >= ID3_DETECT_SIZE && !memcmp(buf, "ID3", 3) && !((buf[5] & 15) || (buf[6] & 0x80) || (buf[7] & 0x80) || (buf[8] & 0x80) || (buf[9] & 0x80))) {
        size_t id3v2Size = (((buf[6] & 0x7f) << 21) | ((buf[7] & 0x7f) << 14) | ((buf[8] & 0x7f) << 7) | (buf[9] & 0x7f)) + 10;
        if ((buf[5] & 16)) {
            id3v2Size += 10;
        }
        return id3v2Size;
    }
    return 0;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3Prepare(uint8_t *buf, uint32_t len)
{
    if ((buf == NULL) || (len <= 0)) {
        MEDIA_LOG_I("%s arg error", __func__);
        return -1;
    }
    int ret;

    if (mp3DemuxerAttr_.id3v2SkipFlag == 0) {
        if (mp3DemuxerAttr_.id3v2Offset == 0) {
            if (len < ID3_DETECT_SIZE) {
                mp3DemuxerRst_.usedInputLength = 0;
                return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
            } else {
                mp3DemuxerAttr_.id3v2Size = AudioDemuxerMp3GetId3v2Size(buf, len);
                mp3DemuxerAttr_.id3v2Offset = mp3DemuxerAttr_.id3v2Size;
            }
        }

        if (mp3DemuxerAttr_.id3v2Offset) {
            MEDIA_LOG_I("mp3 id3v2Offset = %d, input data len %d", mp3DemuxerAttr_.id3v2Offset, len);
            if (len >= mp3DemuxerAttr_.id3v2Offset) {
                mp3DemuxerRst_.usedInputLength = mp3DemuxerAttr_.id3v2Offset;
                mp3DemuxerAttr_.id3v2SkipFlag  = 1;
                len -= mp3DemuxerAttr_.id3v2Offset;
                buf += mp3DemuxerAttr_.id3v2Offset;
                mp3DemuxerAttr_.id3v2Offset = 0;
            } else {
                mp3DemuxerRst_.usedInputLength = len;
                mp3DemuxerAttr_.id3v2Offset = mp3DemuxerAttr_.id3v2Offset - len;
                return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
            }
        }
    }
    mp3DemuxerAttr_.rst = &mp3DemuxerRst_;
    mp3DemuxerAttr_.internalRemainLen = len;
    ret = minimp3DemuxerImpl_.iterateBuf(buf, len, AudioDemuxerMp3IterateCallbackForPrepare, &mp3DemuxerAttr_);
    if (ret != 1) {
        if (mp3DemuxerAttr_.id3v2SkipFlag) {
            return AUDIO_DEMUXER_PREPARE_NEED_MORE_DATA;
        }
        return AUDIO_DEMUXER_PREPARE_UNMATCHED_FORMAT;
    }

    mp3DemuxerAttr_.bitRate    = mp3DemuxerRst_.frameBitrateKbps;
    mp3DemuxerAttr_.sampleRate = mp3DemuxerRst_.frameSampleRate;
    mp3DemuxerAttr_.channelNum = mp3DemuxerRst_.frameChannels;
    MEDIA_LOG_I("mp3 file: sample_rate %d, channels %d, bitrate %d kbps", mp3DemuxerRst_.frameSampleRate, mp3DemuxerRst_.frameChannels, mp3DemuxerRst_.frameBitrateKbps);
    MEDIA_LOG_I("mp3 file: file_size = %d, id3v2_size = %d", mp3DemuxerAttr_.fileSize, mp3DemuxerAttr_.id3v2Size);
    return AUDIO_DEMUXER_SUCCESS;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3Process(uint8_t *buf, uint32_t len)
{
    if ((buf == NULL) || (len <= 0)) {
        MEDIA_LOG_I("%s arg error", __func__);
        return AUDIO_DEMUXER_ERROR;
    }
    int ret = 0;
    uint32_t processLen = len;
    AudioDemuxerMp3IgnoreTailZero(buf, &processLen);
    mp3DemuxerAttr_.rst = &mp3DemuxerRst_;
    mp3DemuxerAttr_.internalRemainLen = processLen;
    ret = minimp3DemuxerImpl_.iterateBuf(buf, processLen, AudioDemuxerMp3IterateCallback, &mp3DemuxerAttr_);

    if (mp3DemuxerAttr_.mp3SeekFlag == 1 && mp3DemuxerAttr_.discardItemCount < MP3_SEEK_DISCARD_ITEMS) {
        memset(mp3DemuxerRst_.frameBuffer, 0, mp3DemuxerRst_.frameLength);
        mp3DemuxerAttr_.discardItemCount++;
    } else {
        mp3DemuxerAttr_.discardItemCount = 0;
        mp3DemuxerAttr_.mp3SeekFlag = 0;
    }
    if (ret == 0 || ret == 1) {
        return AUDIO_DEMUXER_SUCCESS;
    } else {
        return AUDIO_DEMUXER_ERROR;
    }
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3FreeFrame(uint8_t *frame)
{
    if (frame) {
        free(frame);
        return 0;
    } else {
        return -1;
    }
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3Seek( uint32_t pos, uint8_t *buf, uint32_t len, AudioDemuxerRst *rst)
{
    return 0;
}

int Minimp3DemuxerPlugin::AudioDemuxerMp3GetSeekPosition(uint32_t targetTtimeS, uint64_t *pos)
{
    if (!pos) {
        MEDIA_LOG_I("pos NULL error");
        return AUDIO_DEMUXER_ERROR;
    }
    uint32_t targetPos = targetTtimeS * mp3DemuxerAttr_.bitRate * 1000 / 8 + mp3DemuxerAttr_.id3v2Size;
    *pos = (uint64_t)targetPos;
    mp3DemuxerAttr_.mp3SeekFlag = 1;
    return 0;
}

namespace {

    int Sniff(const std::string& name, std::shared_ptr<DataSource> dataSource)
    {
        return 100;
    }

    Status RegisterPlugins(const std::shared_ptr<Register>& reg)
    {
        MEDIA_LOG_D("RegisterPlugins called.");
        if (!reg) {
            MEDIA_LOG_E("RegisterPlugins failed due to null pointer for reg.");
            return Status::ERROR_INVALID_PARAMETER;
        }

        std::string pluginName = "Minimp3DemuxerPlugin";
        DemuxerPluginDef regInfo;
        regInfo.name = pluginName;
        regInfo.description = "adapter for minimp3 demuxer plugin";
        regInfo.rank = 100;
        regInfo.creator = [](const std::string &name) -> std::shared_ptr<DemuxerPlugin> {
            return std::make_shared<Minimp3DemuxerPlugin>(name);
        };
        regInfo.sniffer = Sniff;
        auto rtv = reg->AddPlugin(regInfo);
        if (rtv != Status::OK) {
            MEDIA_LOG_E("RegisterPlugins AddPlugin failed with return %d", static_cast<int>(rtv));
        }
        return Status::OK;
    }
}

PLUGIN_DEFINITION(Minimp3Demuxer, LicenseType::LGPL, RegisterPlugins, [] {});

}
}
}