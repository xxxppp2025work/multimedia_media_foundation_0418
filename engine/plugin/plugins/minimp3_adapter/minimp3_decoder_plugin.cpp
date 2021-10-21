#define LOG_TAG "Minimp3DecoderPlugin"

#include "minimp3_decoder_plugin.h"
#include <cstring>
#include <map>
#include <set>
#include "utils/constants.h"
#include "utils/memory_helper.h"

#include "plugin/common/plugin_audio_tags.h"
#include "plugin/common/plugin_buffer.h"
#include "plugin/interface/codec_plugin.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace {
    Status RegisterDecoderPlugins(const std::shared_ptr<Register>& reg);
    const uint32_t BUFFER_ITEM_CNT = 6;
    void UpdatePluginDefinition(CodecPluginDef& definition);
}

Minimp3DecoderPlugin::Minimp3DecoderPlugin(std::string name)
    : CodecPlugin(std::move(name)),
      mp3Parameter_(),
      outBufferQ_("adecPluginQueue", BUFFER_ITEM_CNT)
{
    memset(&mp3DecoderAttr_, 0, sizeof(AudioDecoderMp3Attr));
    MEDIA_LOG_I("Minimp3DecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Minimp3DecoderPlugin::~Minimp3DecoderPlugin()
{
    MEDIA_LOG_I("~Minimp3DecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Status Minimp3DecoderPlugin::Init()
{
    minimp3DecoderImpl_ = Minimp3GetOpt();
    AudioDecoderMp3Open(NULL);
    state_ = State::INITIALIZED;
    mp3Parameter_[Tag::REQUIRED_OUT_BUFFER_CNT] = (uint32_t)BUFFER_ITEM_CNT;
    return Status::OK;
}

Status Minimp3DecoderPlugin::Deinit()
{
    AudioDecoderMp3Close();
    state_ = State::DESTROYED;
    return Status::OK;
}

Status Minimp3DecoderPlugin::SetParameter(Tag tag, const ValueType& value)
{
    mp3Parameter_.insert(std::make_pair(tag, value));
    return Status::OK;
}

Status Minimp3DecoderPlugin::GetParameter(Tag tag, ValueType& value)
{
    auto res = mp3Parameter_.find(tag);
    if (res != mp3Parameter_.end()) {
        value = res->second;
        return Status::OK;
    }
    return Status::ERROR_INVALID_PARAMETER;
}

Status Minimp3DecoderPlugin::Prepare()
{
    if (state_ != State::INITIALIZED && state_ != State::PREPARED) {
        return Status::ERROR_WRONG_STATE;
    }

    state_ = State::PREPARED;
    outBufferQ_.SetActive(true);

    return Status::OK;
}

Status Minimp3DecoderPlugin::Reset()
{
    mp3Parameter_.clear();
    outBufferQ_.Clear();
    state_ = State::INITIALIZED;
    return Status::OK;
}

Status Minimp3DecoderPlugin::Start()
{
    state_ = State::RUNNING;
    outBufferQ_.SetActive(true);

    return Status::OK;
}

Status Minimp3DecoderPlugin::Stop()
{
    state_ = State::INITIALIZED;
    outBufferQ_.SetActive(false);
    return Status::OK;
}

bool Minimp3DecoderPlugin::IsParameterSupported(Tag tag) 
{
    return true;
}

std::shared_ptr<Allocator> Minimp3DecoderPlugin::GetAllocator()
{
    return NULL;
}

Status Minimp3DecoderPlugin::SetCallback(const std::shared_ptr<Callback>& cb)
{
    return Status::OK;
}

Status Minimp3DecoderPlugin::QueueOutputBuffer(const std::shared_ptr<Buffer>& outputBuffers, int32_t timeoutMs)
{
    MEDIA_LOG_I("queue out put");
    (void)timeoutMs;
    outBufferQ_.Push(outputBuffers);

    return Status::OK;
}

Status Minimp3DecoderPlugin::SendDataFromBufferLocked(const std::shared_ptr<Buffer>& inputBuffer)
{
    if (state_ != State::RUNNING) {
        MEDIA_LOG_W("queue input buffer in wrong state");
        return Status::ERROR_WRONG_STATE;
    }

    bool eos = false;
    std::shared_ptr<Buffer> outBuffer;
    outBuffer = outBufferQ_.Pop();
    if (inputBuffer == nullptr || (inputBuffer->flag & BUFFER_FLAG_EOS) != 0) {
        eos = true;
        outBuffer->GetMemory()->Reset();
        outBuffer->flag = BUFFER_FLAG_EOS;
    } else {
        if (outBuffer == nullptr || outBuffer->IsEmpty()) {
            return Status::OK;
        }
        int ret = AudioDecoderMp3Process(inputBuffer, outBuffer);
        if (ret != 0) {
            outBufferQ_.Push(outBuffer);
        } else {
            NotifyOutputBufferDone(outBuffer);
        }
    }
    if (eos) {
        MEDIA_LOG_I("eos received");
        NotifyOutputBufferDone(outBuffer);
        return Status::END_OF_STREAM;
    }

    return Status::OK;
}

Status Minimp3DecoderPlugin::SendDataFromBuffer(const std::shared_ptr<Buffer>& inputBuffer)
{
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("decoder does not support fd buffer");
        return Status::ERROR_INVALID_DATA;
    }

    Status ret = SendDataFromBufferLocked(inputBuffer);
    NotifyInputBufferDone(inputBuffer);

    return ret;
}

Status Minimp3DecoderPlugin::QueueInputBuffer(const std::shared_ptr<Buffer>& inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_D("queue input buffer");
    (void)timeoutMs;
    Status status = SendDataFromBuffer(inputBuffer);
    if (status != Status::OK) {
        return status;
    }
    return Status::OK;
}

Status Minimp3DecoderPlugin::Flush()
{
    return Status::OK;
}

Status Minimp3DecoderPlugin::SetDataCallback(const std::weak_ptr<DataCallback>& dataCallback) 
{
    dataCb_ = dataCallback;
    return Status::OK;
}

void Minimp3DecoderPlugin::NotifyInputBufferDone(const std::shared_ptr<Buffer>& input)
{
    auto ptr = dataCb_.lock();
    if (ptr != nullptr) {
        ptr->OnInputBufferDone(input);
    }
}

void Minimp3DecoderPlugin::NotifyOutputBufferDone(const std::shared_ptr<Buffer>& output)
{
    auto ptr = dataCb_.lock();
    if (ptr != nullptr) {
        ptr->OnOutputBufferDone(output);
    }
}

void Minimp3DecoderPlugin::AudioDecoderMp3Open(void *userData)
{
    Mp3DecoderSample *pcmData = (Mp3DecoderSample*)calloc(MP3_MAX_SAMPLES_PER_FRAME, sizeof(Mp3DecoderSample));
    if (pcmData == nullptr) {
        goto exit;
    }
    mp3DecoderAttr_.userData = userData;
    mp3DecoderAttr_.pcm = pcmData;

    Minimp3WrapperMp3decInit(&mp3DecoderAttr_.mp3DecoderHandle);

exit:
    return;
}

int  Minimp3DecoderPlugin::AudioDecoderMp3Close()
{
    if (mp3DecoderAttr_.pcm) {
        free(mp3DecoderAttr_.pcm);
        mp3DecoderAttr_.pcm = NULL;
    }
    return 0;
}

int  Minimp3DecoderPlugin::AudioDecoderMp3Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer)
{
    auto inData  = inBuffer->GetMemory();
    auto outData = outBuffer->GetMemory();
    int ret = -1;
    Minimp3WrapperMp3decFrameInfo frameInfo;
    int sampleCount = minimp3DecoderImpl_.decoderFrame(&mp3DecoderAttr_.mp3DecoderHandle, inData->GetReadOnlyData(), inData->GetSize(), mp3DecoderAttr_.pcm, &frameInfo);
    if (sampleCount > 0) {
        if (frameInfo.frame_bytes) {
            ret = 0;
            uint32_t pcmLength = sampleCount * sizeof(Mp3DecoderSample) * frameInfo.channels;
            if (pcmLength == 0 || pcmLength >= 16 * 1024) {
                return -1;
            }

            if (outData->GetCapacity() >= pcmLength) {
                outData->Write((uint8_t *)mp3DecoderAttr_.pcm, pcmLength);
                MEDIA_LOG_I("pcmLength = %d", pcmLength);
            } else {
                MEDIA_LOG_W("not enough buffer memory");
                return -1;
            }
        }
    } else if (sampleCount == 0) {
        ret = 2;
    } else {
        ret = -1;
    }

    return ret;
}

namespace {
    std::shared_ptr<CodecPlugin> Minimp3DecoderCreator(const std::string& name)
    {
        return std::make_shared<Minimp3DecoderPlugin>(name);
    }

    Status RegisterDecoderPlugins(const std::shared_ptr<Register>& reg)
    {
        MEDIA_LOG_D("RegisterPlugins called.");
        if (!reg) {
            MEDIA_LOG_E("RegisterPlugins failed due to null pointer for reg.");
            return Status::ERROR_INVALID_PARAMETER;
        }

        CodecPluginDef definition;
        definition.name      = "Minimp3DecoderPlugin";
        definition.codecType = CodecType::AUDIO_DECODER;
        definition.rank      = 100;
        definition.creator   = Minimp3DecoderCreator, UpdatePluginDefinition(definition);
        if (reg->AddPlugin(definition) != Status::OK) {
            MEDIA_LOG_W("register minimp3 decoder plugin failed");
        }
        return Status::OK;
    }

    void UpdatePluginDefinition(CodecPluginDef& definition)
    {
        Capability cap("audio/unknown");
        cap.SetMime(OHOS::Media::MEDIA_MIME_AUDIO_MPEG)
                .AppendFixedKey<uint32_t>(Capability::Key::AUDIO_MPEG_VERSION, 1)
                .AppendIntervalKey<uint32_t>(Capability::Key::AUDIO_MPEG_LAYER, 3, 3); // 3

        MEDIA_LOG_W("UpdatePluginDefinition\n");
        DiscreteCapability<uint32_t> values = {8000, 16000, 22050, 44100, 48000};
        cap.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_RATE, values);

        DiscreteCapability<AudioChannelLayout> channelLayoutValues;
        channelLayoutValues.push_back(AudioChannelLayout::MONO);
        cap.AppendDiscreteKeys<AudioChannelLayout>(Capability::Key::AUDIO_CHANNEL_LAYOUT, channelLayoutValues);

        DiscreteCapability<AudioSampleFormat> sampleFmtValues = {AudioSampleFormat::S32, AudioSampleFormat::S16};
        cap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, sampleFmtValues);

        definition.inCaps.push_back(cap);
    }

    void UnRegisterAudioDecoderPlugin()
    {
        return;
    }
}

PLUGIN_DEFINITION(Minimp3Decoder, LicenseType::LGPL, RegisterDecoderPlugins, [] {});
}
}
}