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
#ifndef WIN32
#include <sys/types.h>
#include <unistd.h>
#define O_BINARY 0 // which is not defined for Linux
#else
#include <direct.h>
#endif
#include <format.h>
#include <fstream>
#include <thread>
#include "gtest/gtest.h"
#include "foundation/osal/filesystem/file_system.h"
#include "i_engine_factory.h"
#include "i_recorder_engine.h"
#include "recorder_param.h"
#include "../st/audiocapture/audio_capture_creator.h"
#include "media_errors.h"
#ifndef WIN32
#define RESOURCE_DIR "/data/test/media/"
#define HST_WORKING_DIR "/data/test/media/"
using namespace testing::ext;
#else
#define RESOURCE_DIR "F:/code/histreamer_dev/cmake-build-debug/_deps/resource-src/media"
#define HST_WORKING_DIR "F:/code/histreamer_dev/cmake-build-debug/bin"
#endif

//using namespace OHOS::Media::Plugin;
//using namespace OHOS::Media::Test;

extern "C" {
__attribute__((visibility("default"))) OHOS::Media::IEngineFactory* CreateEngineFactory();
}

using namespace OHOS::Media;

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

bool g_playFinished = false;
bool g_seekFinished = false;
class PlayerCallbackImpl : public IPlayerEngineObs {
public:
    void SetPlayer(IPlayerEngine* player)
    {
        player_ = player;
    }

    void OnError(PlayerErrorType errorType, int32_t errorCode) override
    {
        if (errorCode == MSERR_SEEK_FAILED) {
            g_seekFinished = true;
        }
    }
    void OnInfo(PlayerOnInfoType type, int32_t extra, const Format& infoBody) override
    {
        if (type == INFO_TYPE_EOS && !g_playFinished) {
            player_->Seek(0, PlayerSeekMode::SEEK_PREVIOUS_SYNC);
        }
        if (type == INFO_TYPE_STATE_CHANGE && extra == PLAYER_PLAYBACK_COMPLETE) {
            g_playFinished = true;
        }
        if (type == INFO_TYPE_STATE_CHANGE && extra == PLAYER_STATE_ERROR) {
            g_playFinished = true;
        }
        if (type == INFO_TYPE_SEEKDONE) {
            g_seekFinished = true;
        }
    }
private:
    IPlayerEngine* player_ {nullptr};
};
std::shared_ptr<IPlayerEngineObs> gCallback = std::make_shared<PlayerCallbackImpl>();

std::unique_ptr<IPlayerEngine> CreatePlayer()
{
    auto engineFactory = std::unique_ptr<OHOS::Media::IEngineFactory>(CreateEngineFactory());
    auto player = engineFactory->CreatePlayerEngine(0, 0);
    std::static_pointer_cast<PlayerCallbackImpl>(gCallback)->SetPlayer(player.get());
    player->SetObs(gCallback);
    g_playFinished = false;
    return player;
}

std::unique_ptr<IRecorderEngine> CreateRecorder()
{
    auto engineFactory = std::unique_ptr<OHOS::Media::IEngineFactory>(CreateEngineFactory());
    auto recorder = engineFactory->CreateRecorderEngine(0, 0, 0, 0); // 0
    auto obs = std::make_shared<RecorderEngineObs>();
    recorder->SetObs(obs);
    return recorder;
}

    // @test(data="pcmSources", tags=audio_record_fast)
TEST(TestFastAudioRecorder, Test_single_audio_fd_recorder)
{
    std::string pcmPath = std::string(RESOURCE_DIR "/PCM/44100_2_02.pcm");
    std::string filePath = std::string(std::string(HST_WORKING_DIR) + "/test.m4a");
    OHOS::Media::OSAL::FileSystem::MakeMultipleDir(std::string(HST_WORKING_DIR));
    OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(std::string(HST_WORKING_DIR));
    int fd;
    fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission;
    ASSERT_TRUE(fd >= 0);

    auto recorder = CreateRecorder();
    int32_t audioSourceId = 0;
    OHOS::AudioStandard::AudioCaptureCreator::GetInstance().SetPcmPath(pcmPath);
    recorder->SetAudioSource(AudioSourceType::AUDIO_MIC, audioSourceId);
    recorder->SetOutputFormat(OutputFormatType::FORMAT_M4A);
    auto audSampleRate = AudSampleRate{44100};
    auto audChannel = AudChannel{2};
    auto audBitRate = AudBitRate{320000};
    auto auEncoder = AudEnc{AudioCodecFormat::AAC_LC};
    recorder->Configure(audioSourceId, audSampleRate);
    recorder->Configure(audioSourceId, audChannel);
    recorder->Configure(audioSourceId, audBitRate);
    recorder->Configure(audioSourceId, auEncoder);
    auto outFileFD = OutFd {fd};
    recorder->Configure(DUMMY_SOURCE_ID, outFileFD);
    ASSERT_EQ(0, recorder->Prepare());
    ASSERT_EQ(0, recorder->Start());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, recorder->Pause());
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    ASSERT_EQ(0, recorder->Resume());
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    ASSERT_EQ(0, recorder->Stop());
    auto player = CreatePlayer();
    ASSERT_EQ(0, player->SetSource(filePath));
    ASSERT_EQ(0, player->Prepare());
    ASSERT_EQ(0, player->Play());
    std::this_thread::sleep_for(std::chrono::milliseconds(5000));
    ASSERT_EQ(0, player->Stop());
    ASSERT_EQ(0, close(fd));
}