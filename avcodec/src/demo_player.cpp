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
#define LOG_TAG "demoPlayer"

#include "inner_api/module/media_demuxer.h"
#include "inner_api/module/media_codec.h"
#include "inner_api/module/audio_sink.h"

using namespace OHOS::Media;
enum class MusicClass { MP3, AAC_LC, AAC_HE, AAC_HE2, AAC_LOAS, M4A, WAV, APE, FLAC, OGG, AVS3DA, AVS3GP, TS };

constexpr bool SINGLE_LOOP = true;

std::string GetMusicUri(MusicClass musicClass)
{
    std::string uri = RESOURCE_DIR "/";
    if (uri != RESOURCE_DIR "/") {
        return uri;
    }
    switch (musicClass) {
        case MusicClass::MP3:
            uri += "MP3/MP3_LONG_48000_32.mp3";
            break;
        case MusicClass::AAC_LC:
            uri += "AAC/AAC_LONG_48000_32.aac";
            break;
        case MusicClass::AAC_HE:
            uri += "AAC/AAC_LONG_48000_32.aac";
            break;
        case MusicClass::AAC_HE2:
            uri += "AAC/AAC_LONG_48000_32.aac";
            break;
        case MusicClass::AAC_LOAS:
            uri += "AAC/AAC_LONG_48000_32.aac";
            break;
        case MusicClass::M4A:
            uri += "M4A/MPEG-4_48000_32_LONG.m4a";
            break;
        case MusicClass::APE:
            uri += "APE/APE_16000-16_1.ape";
            break;
        case MusicClass::FLAC:
            uri += "FLAC/FALC_11025_16_2.flac";
            break;
        case MusicClass::OGG:
            uri += "OGG/64k_48000_2.ogg";
            break;
        case MusicClass::WAV:
            uri += "WAV/vorbis_48000_32_SHORT.wav";
            break;
        case MusicClass::AVS3DA:
            uri += "AVS3DA/21_Bluebirds_ADM_bed5.1.2_obj2_ADM.mp4";
            // uri += "AVS3DA/21_ANYTHING_YOU_WANT_ADM_bed5.1.2_obj2_ADM.mp4";
            break;
        case MusicClass::AVS3GP:
            uri += "../demo_resource/video/1h264_320x240_60.3gp";
            break;
        case MusicClass::TS:
            uri += "TS/h264_aac_270p_10r_voiced.ts"; // h264_320x240_60.ts
            break;
        default:
            uri += "MP3/MP3_LONG_48000_32.mp3";
            break;
    }
    return uri;
}

bool IsAudioMime(const std::string& mime)
{
    return mime.find("audio/") == 0;
}

int GetAudioMime(std::string &audioMime, std::vector<std::shared_ptr<Plugin::Meta>> streamsMeta) {
    int streamCnt = streamsMeta.size();
    if (streamCnt <= 0) {
        std::cout << "streamCnt <= 0" << endl;
        return 0;
    }
    for (int i = 0; i < streamCnt; ++i) {
        if (streamsMeta[i].Empty()) {
            std::cout << "PrepareStreams, unsupported stream with trackId = " << i << endl);
            continue;
        }
        std::string mime;
        uint32_t trackId = 0;
        if (!streamsMeta[i]->Get<Plugin::Tag::MIME>(mime) ||
            !streamsMeta[i]->Get<Plugin::Tag::TRACK_ID>(trackId)) {
            std::cout << "PrepareStreams failed to extract mime or trackId." << endl;
            continue;
        }
        if (IsAudioMime(mime)) {
            audioMime = mime;
            std::cout << "PrepareStreams, audio stream with trackId = " trackId << endl;
            return i;
        }
    }
    return -1;
}

int main(int argc, char* argv[])
{
    auto demuxer = std::make_shared<MediaDemuxer>();
    if (demuxer == nullptr) {
        std::cout << "demuxer == nullptr" << endl;
        return 0;
    }
    demuxer->SetDataSource(std::make_shared<MediaSource>(GetMusicUri(MusicClass::MP3)));
    vector<std::shared_ptr<Plugin::Meta>> streamsMeta = demuxer -> GetStreamMetaInfo();
    std::string audioMime;
    int audioTrackIndex = GetAudioMime(audioMime, streamsMeta);
    if (audioTrackIndex == -1) {
        std::cout << "audioTrackIndex == -1" << endl;
        return 0;
    }
    auto codec = std::make_shared<MediaCodec>();
    if (codec == nullptr) {
        std::cout << "codec == nullptr" << endl;
        return 0;
    }
    codec->init(audioMime, false);
    codec->Prepare();
    demuxer->SetOutputBufferQueue(codec->GetInputBufferQueue());
    auto audioSink = std::make_shared<AudioSink>();
    if (audioSink == nullptr) {
        std::cout << "audioSink == nullptr" << endl;
        return 0;
    }
    audioSink->Init(streamsMeta[audioTrackIndex]);
    audioSink->Prepare();
    codec->SetOutputBufferQueue(audioSink->GetInputBufferQueue());
    demuxer->Start();
    codec->Start();
    audioSink->Start();
    std::cout << "please input any char to exit" << endl;
    char c;
    std::cin >> c;
    return 0;
}
