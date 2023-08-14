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
#include "../st/helper/test_recorder.hpp"
#include "gtest/gtest.h"
#include "foundation/osal/filesystem/file_system.h"
#include "i_engine_factory.h"
#include "i_recorder_engine.h"
#include "recorder_param.h"
#include "../st/audiocapture/audio_capture_creator.h"
#ifndef WIN32
#define RESOURCE_DIR "/data/test/media/"
#define HST_WORKING_DIR "/data/test/media/"
using namespace testing::ext;
#else
#define RESOURCE_DIR "F:/code/histreamer_dev/cmake-build-debug/_deps/resource-src/media"
#define HST_WORKING_DIR "F:/code/histreamer_dev/cmake-build-debug/bin"
#endif

//using namespace OHOS::Media::Plugin;
using namespace OHOS::Media::Test;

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

int fd;
extern int errno;
    // @test(data="pcmSources", tags=audio_record_fast)
TEST(TestFastAudioRecorder, Test_single_audio_fd_recorder)
{

    std::string pcmPath = std::string(RESOURCE_DIR "/PCM/44100_2_02.pcm");
    std::string filePath = std::string(std::string("F:/test.m4a"));
    AudioRecordSource recordSource = AudioRecordSource(pcmPath, 44100, 2, 320000);
    ASSERT_TRUE(OHOS::Media::OSAL::FileSystem::MakeMultipleDir(filePath));
    OHOS::Media::OSAL::FileSystem::RemoveFilesInDir(filePath);

    auto engineFactory = std::unique_ptr<OHOS::Media::IEngineFactory>(CreateEngineFactory());
    auto recorder = engineFactory->CreateRecorderEngine(0, 0, 0);
    auto obs = std::make_shared<RecorderEngineObs>();
    recorder->SetObs(obs);

    fd = open(filePath.c_str(), O_RDWR | O_CREAT | O_BINARY, 0644); // 0644, permission
    std::cout << "errno = " << errno << std::endl;
    ASSERT_TRUE(fd >= 0);
    recordSource.UseOutFd(fd);

    int32_t audioSourceId= 0;
    OHOS::AudioStandard::AudioCaptureCreator::GetInstance().SetPcmPath(pcmPath);
    recorder->SetAudioSource(AudioSourceType::AUDIO_MIC,audioSourceId);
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
    ASSERT_EQ(0, close(fd));
}





