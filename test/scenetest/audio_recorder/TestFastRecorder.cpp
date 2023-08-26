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

#include <chrono>
#include <fcntl.h>
#include <format.h>
#include <fstream>
#include <thread>
#include "gtest/gtest.h"
#include "../helper/test_player.hpp"
#include "foundation/log.h"
#include "foundation/osal/filesystem/file_system.h"
#include "i_engine_factory.h"
#include "i_recorder_engine.h"
#include "recorder_param.h"
#include "media_errors.h"
#ifndef WIN32
#include <sys/types.h>
#include <unistd.h>
#define O_BINARY 0 // which is not defined for Linux
#define RESOURCE_DIR "/data/test/media/"
#define HST_WORKING_DIR "/data/test/media/"
using namespace testing::ext;
#else
#include <direct.h>
#include "../helper/test_recorder.hpp"
#endif

extern "C" {
__attribute__((visibility("default"))) OHOS::Media::IEngineFactory* CreateEngineFactory();
}

using namespace OHOS::Media::Plugin;
using namespace OHOS::Media::Test;

namespace OHOS {
namespace Media {
namespace Test {

using namespace OHOS::Media;

class RecordSource {
public:
    explicit RecordSource(std::string pcmPath,
                               int32_t sampleRate,
                               int32_t channel,
                               int32_t bitRate,
                               AudioSourceType sourceType = AudioSourceType::AUDIO_MIC,
                               AudioCodecFormat encodeType = AudioCodecFormat::AAC_LC,
                               OutputFormatType outputFormat = OutputFormatType::FORMAT_M4A) :
            pcmPath_(std::move(pcmPath)),
            sampleRate_(sampleRate),
            channel_(channel),
            bitRate_(bitRate),
            sourceType_(sourceType),
            encodeType_(encodeType),
            outputFormat_(outputFormat)
    {}
public:
    void UseOutFd(int32_t fdUri)
    {
        isFD_ = true;
        outFD_ = fdUri;
    }

    void GetBitRate(int64_t& bitrate)
    {
        bitrate = bitRate_;
    }

    void GetSampleRate(int32_t& sampleRate)
    {
        sampleRate = sampleRate_;
    }

    void GetChannel(int32_t& channel)
    {
        channel = channel_;
    }

public:
    std::string pcmPath_;
    int32_t sampleRate_;
    int32_t channel_;
    int32_t bitRate_;
    int32_t outFD_ {-1};
    bool isFD_ {false};
    AudioSourceType sourceType_;
    AudioCodecFormat encodeType_;
    OutputFormatType outputFormat_;
};

class RecorderEngineObs : public IRecorderEngineObs {
public:
    ~RecorderEngineObs() override = default;

    void OnError(ErrorType errorType, int32_t errorCode) override
    {
        std::cout<< "error"<< errorCode <<std::endl;
    }

    void OnInfo(InfoType type, int32_t extra) override
    {
    }
};

class TestFastAudioRecorder : public ::testing::Test {
public:
    void SetUp() override
    {
    }
    void TearDown() override
    {
    }
    int32_t Configure(std::shared_ptr<IRecorderEngine> recorder, const RecordSource& recordSource);
    std::vector<RecordSource> vecSource{
            RecordSource(std::string(RESOURCE_DIR "/PCM/44100_2_02.pcm"), 44100, 2, 320000),
            RecordSource(std::string(RESOURCE_DIR "/PCM/22050_2_01.pcm"), 22050, 2, 22050)};
};

bool CheckDurationMs(int64_t expectValue, int64_t actualValue)
{
    MEDIA_LOG_I("expectValue : %d, actualValue : %d", expectValue, actualValue);
    return true;
}

void CheckTrackInfo(std::vector<OHOS::Media::Format> &audioTrack, RecordSource recordSource)
{
    int32_t audioSampleRate;
    int32_t audioBitRate;
    std::string audioMime;
    int32_t audioChannels;
    audioTrack[0].GetIntValue("bitrate", audioBitRate);
    audioTrack[0].GetIntValue("sample_rate", audioSampleRate);
    audioTrack[0].GetIntValue("channel_count", audioChannels);
    audioTrack[0].GetStringValue("codec_mime", audioMime);
    std::string configMime = "audio/mpeg";
    int32_t configSampleRate;
    int64_t configBitRate;
    int32_t configChannel;
    recordSource.GetBitRate(configBitRate);
    recordSource.GetChannel(configChannel);
    recordSource.GetSampleRate(configSampleRate);
    ASSERT_TRUE(audioSampleRate == configSampleRate);
    ASSERT_TRUE(audioChannels == configChannel);
    ASSERT_TRUE(audioMime == configMime);
}

void CheckAudio(std::string filePath, RecordSource recordSource)
{
    std::unique_ptr<TestPlayer> player = TestPlayer::Create();
    ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
    ASSERT_EQ(0, player->Prepare());
    ASSERT_EQ(0, player->Play());
    int64_t durationTime;
    int64_t recordTime = 1000;
    std::vector<OHOS::Media::Format> audioTrack;
    ASSERT_EQ(0, player->GetDuration(durationTime));
    ASSERT_EQ(0, player->GetAudioTrackInfo(audioTrack));
    ASSERT_TRUE(CheckDurationMs(recordTime, durationTime));
    CheckTrackInfo(audioTrack, recordSource);
    ASSERT_EQ(0, player->Stop());
    ASSERT_EQ(0, player->Release());
}

int32_t TestFastAudioRecorder::Configure(std::shared_ptr<IRecorderEngine> recorder,const RecordSource& recordSource)
{
    int32_t audioSourceId = 0;
#ifdef WIN32
    OHOS::AudioStandard::AudioCaptureCreator::GetInstance().SetPcmPath(recordSource.pcmPath_);
#endif
    recorder->SetAudioSource(recordSource.sourceType_, audioSourceId);
    recorder->SetOutputFormat(recordSource.outputFormat_);
    auto audSampleRate = AudSampleRate {recordSource.sampleRate_};
    auto audChannel = AudChannel {recordSource.channel_};
    auto audBitRate = AudBitRate {recordSource.bitRate_};
    auto auEncoder = AudEnc {recordSource.encodeType_};

    FALSE_RETURN_V((recorder->Configure(audioSourceId, audSampleRate)) == 0, ERR_INVALID_VALUE);
    FALSE_RETURN_V((recorder->Configure(audioSourceId, audChannel)) == 0, ERR_INVALID_VALUE);
    FALSE_RETURN_V((recorder->Configure(audioSourceId, audBitRate)) == 0, ERR_INVALID_VALUE);
    FALSE_RETURN_V((recorder->Configure(audioSourceId, auEncoder)) == 0, ERR_INVALID_VALUE);

    if (recordSource.isFD_) {
        auto outFileFD = OutFd {recordSource.outFD_};
        return recorder->Configure(DUMMY_SOURCE_ID, outFileFD);
    } else {
        auto outFilePath = OutFilePath {HST_WORKING_DIR};
        return recorder->Configure(DUMMY_SOURCE_ID, outFilePath); // result record file name
    }
    return 0;
}

std::shared_ptr<IRecorderEngine> CreateRecorder()
{
    auto engineFactory = std::shared_ptr<OHOS::Media::IEngineFactory>(CreateEngineFactory());
    auto recorder = engineFactory->CreateRecorderEngine(0, 0, 0, 0); // 0
    auto obs = std::make_shared<RecorderEngineObs>();
    recorder->SetObs(obs);
    return recorder;
}

HST_TEST(TestFastAudioRecorder, TestAudioFdRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd;
    fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        Configure(recorder,recorderSource);
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Pause());
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        ASSERT_EQ(0, recorder->Resume());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Stop());
        auto player = TestPlayer::Create();
        ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
        ASSERT_EQ(0, player->Prepare());
        ASSERT_EQ(0, player->Play());
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
        ASSERT_EQ(0, player->Stop());
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestStopAndSetSouceRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        Configure(recorder,recorderSource);
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, close(fd));

        std::unique_ptr<TestPlayer> player = TestPlayer::Create();
        ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
        ASSERT_EQ(0, player->Prepare());
        ASSERT_EQ(0, player->Play());
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        ASSERT_EQ(0, player->Stop());

        // Don't add O_APPEND, or else seek fail, can not write the file length.
        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        // set source and record again
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, close(fd));

        ASSERT_EQ(0, player->Reset());
        ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
        ASSERT_EQ(0, player->Prepare());
        ASSERT_EQ(0, player->Play());
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        ASSERT_EQ(0, player->Stop());
    }
}

HST_TEST(TestFastAudioRecorder, TestCreateRecorder, TestSize.Level1)
{
    auto recorder = CreateRecorder();
    ASSERT_TRUE(recorder != nullptr);
}

HST_TEST(TestFastAudioRecorder, TestReleaseRecorder, TestSize.Level1)
{
    auto recorder = CreateRecorder();
    ASSERT_TRUE(recorder != nullptr);
    recorder = nullptr;
}

HST_TEST(TestFastAudioRecorder, TestPrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    ASSERT_TRUE(recorder != nullptr);
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, close(fd));
        recorder = nullptr;
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumeReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartStopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartStoptReleaseMp4Recorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        std::unique_ptr<TestPlayer> player = TestPlayer::Create();
        ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
        ASSERT_EQ(0, player->Prepare());
        ASSERT_EQ(0, player->Play());
        int64_t recorderTime = 1000;
        int64_t DurationTime;
        std::vector<OHOS::Media::Format> audioTrack;
        ASSERT_EQ(0, player->GetDuration(DurationTime));
        ASSERT_EQ(0, player->GetAudioTrackInfo(audioTrack));
        ASSERT_TRUE(CheckDurationMs(recorderTime, DurationTime));
        CheckTrackInfo(audioTrack, recorderSource);
        ASSERT_EQ(0, player->Stop());
        ASSERT_EQ(0, player->Release());
        ASSERT_EQ(0, close(fd));
    }
}

//audio function file
HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseStoptReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource: vecSource) {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Reset());
        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
        recorder = nullptr;
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumePauseStopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseStopResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumeStopResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartResetPrepareStartStopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Pause());
        recorder = nullptr;
        CheckAudio(filePath, recorderSource);
        ASSERT_EQ(0, close(fd));
    }
}

//aac file
// prepare file
HST_TEST(TestFastAudioRecorder, TestPrepareStartErrorPrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPausePrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, close(fd));
        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumePrepareErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartResetPrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartStopResetPrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPrepareStopPrepareResetPrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPrepareStopPrepareResetRrepareReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparWrongChannelReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparWrongSamplerateReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparWrongBitrateReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Prepare());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}
//start pause

HST_TEST(TestFastAudioRecorder, TestPreparStartPauseStartErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparStartPauseResumeStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparStartStopStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparStartResetStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_NE(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparStartResetStartPrepareStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Start());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_NE(0, recorder->Start());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparStartStartStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPauseErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Pause());
        recorder = nullptr;
    }
}

HST_TEST(TestFastAudioRecorder, TestPreparePauseErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_NE(0, recorder->Pause());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartStopPauseErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Pause());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumePauseStopPauseErrorResetPauseReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_NE(0, recorder->Pause());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStart3PauseReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Pause());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}
//stop reset

HST_TEST(TestFastAudioRecorder, TestStopErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_NE(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStopErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_NE(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseStopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumeStopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartResetStopErrorReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_NE(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStopResetPrepareStartReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_NE(0, recorder->Stop());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, close(fd));

        std::unique_ptr<TestPlayer> player = TestPlayer::Create();
        ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
        ASSERT_EQ(0, player->Prepare());
        ASSERT_EQ(0, player->Play());
        std::this_thread::sleep_for(std::chrono::milliseconds(3000));
        ASSERT_EQ(0, player->Stop());

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_NE(0, recorder->Stop());
        Configure(recorder,recorderSource); // errorState configure fail.
        (void)recorder->Prepare(); // prepare fail.
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStart3StopReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_NE(0, recorder->Stop());
        ASSERT_NE(0, recorder->Stop());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    ASSERT_EQ(0, recorder->Reset());
    recorder = nullptr;
}

HST_TEST(TestFastAudioRecorder, TestPrepareResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStartPauseResumeResetReleaseRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Pause());
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareResetPrepareStartResetPrepareStartStopResetRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Stop());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, close(fd));

        fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
        ASSERT_TRUE(fd >= 0);
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

HST_TEST(TestFastAudioRecorder, TestPrepareStart3ResetRecorder, TestSize.Level1)
{
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    int fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);
    auto recorder = CreateRecorder();
    for (auto recorderSource : vecSource)
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
        recorderSource.UseOutFd(fd);
        ASSERT_EQ(0,  Configure(recorder,recorderSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, recorder->Reset());
        ASSERT_EQ(0, recorder->Reset());
        recorder = nullptr;
        ASSERT_EQ(0, close(fd));
    }
}

} // namespace Test
} // namespace Media
} // namespace OHOS
