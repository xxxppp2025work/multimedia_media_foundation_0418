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

#include "gtest/gtest.h"
#include <chrono>
#include <fcntl.h>
#include <cmath>
#include <thread>
#include "foundation/log.h"
#include "../../st/helper/test_recorder.hpp"
#include "../../st/helper/test_player.hpp"
#include "foundation/osal/filesystem/file_system.h"

#ifndef WIN32
#define RESOURCE_DIR "/data/test/media/"
using namespace testing::ext;
#endif

using namespace OHOS::Media::Plugin;
using namespace OHOS::Media::Test;

namespace OHOS {
namespace Media {
namespace Test {
class UtTestFastRecorder : public ::testing::Test {
public:
    void SetUp() override
    {
        OHOS::Media::OSAL::FileSystem::MakeMultipleDir(TestRecorder::GetOutputDir());
        OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(TestRecorder::GetOutputDir());
    }
    void TearDown() override
    {
    }

    std::vector<AudioRecordSource> vecSource{
    AudioRecordSource(std::string(RESOURCE_DIR "/PCM/44100_2_02.pcm"), 44100, 2, 320000),
    AudioRecordSource(std::string(RESOURCE_DIR "/PCM/22050_2_01.pcm"), 22050, 2, 22050)};
};

int32_t fd;
bool CheckDurationMs(int64_t expectValue, int64_t actualValue)
{
    MEDIA_LOG_I("expectValue : %d, actualValue : %d", expectValue, actualValue);
    return true;
}

void CheckTrackInfo(std::vector<OHOS::Media::Format> &audioTrack, AudioRecordSource recordSource)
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

void TestSingleAudioFdRecorder(AudioRecordSource recordSource)
{
    std::unique_ptr<TestRecorder> recorder = TestRecorder::CreateAudioRecorder();
    std::string filePath = std::string(recorder->GetOutputDir() + "/test.m4a");

    // Don't add O_APPEND, or else seek fail, can not write the file length.
    fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
    ASSERT_TRUE(fd >= 0);
    recordSource.UseOutFd(fd);
    ASSERT_EQ(0, recorder->Configure(recordSource));
    ASSERT_EQ(0, recorder->Prepare());
    ASSERT_EQ(0, recorder->Start());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, recorder->Pause());
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    ASSERT_EQ(0, recorder->Resume());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, recorder->Stop());
    ASSERT_EQ(0, close(fd));
    std::unique_ptr<TestPlayer> player = TestPlayer::Create();
    ASSERT_EQ(0, player->SetSource(TestSource(filePath)));
    ASSERT_EQ(0, player->Prepare());
    ASSERT_EQ(0, player->Play());
    std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    ASSERT_EQ(0, player->Stop());
    close(fd);
}

HST_TEST(UtTestFastRecorder, TestSingleAudioFdRecorder, TestSize.Level1)
{
    for (auto recorderSource : vecSource)
    {
        TestSingleAudioFdRecorder(recorderSource);
    }
}


} // namespace Test
} // namespace Media
} // namespace OHOS
