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
    constexpr uint32_t mp3MaxSamplePerFrame  = 2304; //(1152 * 2)
    Status RegisterDecoderPlugins(const std::shared_ptr<Register>& reg);
    const uint32_t BUFFER_ITEM_CNT = 6;
    void UpdatePluginDefinition(CodecPluginDef& definition);
}

Minimp3DecoderPlugin::Minimp3DecoderPlugin(std::string name)
    : CodecPlugin(std::move(name)),
      mp3Parameter_(),
      outBufferQ_("adecPluginQueue", BUFFER_ITEM_CNT)
{
    memset_s(&mp3DecoderAttr_, sizeof(mp3DecoderAttr_), 0x00, sizeof(AudioDecoderMp3Attr));
    MEDIA_LOG_I("Minimp3DecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Minimp3DecoderPlugin::~Minimp3DecoderPlugin()
{
    MEDIA_LOG_I("~Minimp3DecoderPlugin, plugin name: %s", pluginName_.c_str());
}

Status Minimp3DecoderPlugin::Init()
{
    minimp3DecoderImpl_ = Minimp3GetOpt();
    AudioDecoderMp3Open(nullptr);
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
    return nullptr;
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
        outBuffer->flag |= BUFFER_FLAG_EOS;
    } else {
        if (outBuffer == nullptr || outBuffer->IsEmpty()) {
            return Status::OK;
        }
        Status ret = AudioDecoderMp3Process(inputBuffer, outBuffer);
        if (ret != Status::OK) {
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
    MEDIA_LOG_I("queue input buffer");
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
    Mp3DecoderSample *pcmData = (Mp3DecoderSample*)calloc(mp3MaxSamplePerFrame, sizeof(Mp3DecoderSample));
    if (pcmData == nullptr) {
        return;
    }
    mp3DecoderAttr_.userData = userData;
    mp3DecoderAttr_.pcm = pcmData;

    Minimp3WrapperMp3decInit(&mp3DecoderAttr_.mp3DecoderHandle);
}

int  Minimp3DecoderPlugin::AudioDecoderMp3Close()
{
    if (mp3DecoderAttr_.pcm) {
        free(mp3DecoderAttr_.pcm);
        mp3DecoderAttr_.pcm = nullptr;
    }
    return 0;
}

Status  Minimp3DecoderPlugin::AudioDecoderMp3Process(std::shared_ptr<Buffer> inBuffer, std::shared_ptr<Buffer> outBuffer)
{
    auto inData  = inBuffer->GetMemory();
    auto outData = outBuffer->GetMemory();
    Minimp3WrapperMp3decFrameInfo frameInfo;
    uint32_t samplesPerFrame;
    uint32_t channels;
    if (mp3Parameter_.find(Tag::AUDIO_CHANNELS) != mp3Parameter_.end()) {
        channels = AnyCast<uint32_t>((mp3Parameter_.find(Tag::AUDIO_CHANNELS))->second);
        MEDIA_LOG_D("channels = %d", channels);
    }

    if (mp3Parameter_.find(Tag::AUDIO_SAMPLE_PER_FRAME) != mp3Parameter_.end()) {
        samplesPerFrame = AnyCast<uint32_t>(mp3Parameter_.find(Tag::AUDIO_SAMPLE_PER_FRAME)->second);
    }
    if (samplesPerFrame != 384 && samplesPerFrame != 576 && samplesPerFrame != 1152) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    MEDIA_LOG_D("channels = %d samplesPerFrame = %d", channels, samplesPerFrame);
    uint32_t probePcmLength  = samplesPerFrame * sizeof(Mp3DecoderSample) * channels;
    if (outData->GetCapacity() < probePcmLength) {
        return Status::ERROR_UNKNOWN;
    }
    int16_t *pcmPtr = (int16_t *)outData->GetWritableData(probePcmLength, 0);
    int sampleCount = minimp3DecoderImpl_.decoderFrame(&mp3DecoderAttr_.mp3DecoderHandle, inData->GetReadOnlyData(), inData->GetSize(), pcmPtr, &frameInfo);
    if (sampleCount > 0) {
        if (frameInfo.frame_bytes) {
            return Status::OK;
        }
    } else if (sampleCount == 0) {
        return Status::ERROR_NOT_ENOUGH_DATA;
    } else {
        return Status::ERROR_UNKNOWN;
    }
}

namespace {
    std::shared_ptr<CodecPlugin> Minimp3DecoderCreator(const std::string& name)
    {
        return std::make_shared<Minimp3DecoderPlugin>(name);
    }

    Status RegisterDecoderPlugins(const std::shared_ptr<Register>& reg)
    {
        MEDIA_LOG_I("RegisterPlugins called.");
        if (!reg) {
            MEDIA_LOG_E("RegisterPlugins failed due to nullptr pointer for reg.");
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
                .AppendIntervalKey<uint32_t>(Capability::Key::AUDIO_MPEG_LAYER, 1, 3); // 3

        DiscreteCapability<uint32_t> values = {8000, 16000, 22050, 44100, 48000, 32000};
        cap.AppendDiscreteKeys(Capability::Key::AUDIO_SAMPLE_RATE, values);

        DiscreteCapability<AudioChannelLayout> channelLayoutValues = {AudioChannelLayout::MONO, AudioChannelLayout::STEREO};
        cap.AppendDiscreteKeys<AudioChannelLayout>(Capability::Key::AUDIO_CHANNEL_LAYOUT, channelLayoutValues);

        DiscreteCapability<AudioSampleFormat> sampleFmtValues = {AudioSampleFormat::S32, AudioSampleFormat::S16, AudioSampleFormat::S16P};
        cap.AppendDiscreteKeys<AudioSampleFormat>(Capability::Key::AUDIO_SAMPLE_FORMAT, sampleFmtValues);

        definition.inCaps.push_back(cap);
        definition.outCaps.emplace_back(Capability(OHOS::Media::MEDIA_MIME_AUDIO_RAW));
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