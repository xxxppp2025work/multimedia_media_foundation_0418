/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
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
#ifndef OHOS_LITE
#include <iostream>
#include <thread>
#include <chrono>

#include "testngpp/testngpp.hpp"
#include "foundation/log.h"
#include "i_recorder_engine.h"
#include "i_engine_factory.h"
#include "recorder.h"

using namespace OHOS::Media;

extern "C" {
__attribute__((visibility("default"))) OHOS::Media::IEngineFactory* CreateEngineFactory();
}

namespace OHOS::Media::Test {

class RecorderEngineObs : public IRecorderEngineObs {
public:
    ~RecorderEngineObs() override = default;

    void OnError(ErrorType errorType, int32_t errorCode) override
    {
        MEDIA_LOG_I("media_standard recorder error : " PUBLIC_LOG_D32 ,errorCode);
    }

    void OnInfo(InfoType type, int32_t extra) override
    {

    }
};

class TestRecorderImpl : public TestRecorder {
public:
    explicit TestRecorderImpl(std::unique_ptr<IRecorderEngine> recoder) : recoder_(std::move(recoder)) {}
    int32_t Start() override;
    int32_t Pause() override;
    int32_t Stop() override;
    int32_t Resume() override;
private:
    std::unique_ptr<IRecorderEngine> recoder_;
};

std::unique_ptr<TestRecorder> TestRecorderImpl::Create()
{
    auto engineFactory = std::unique_ptr<OHOS::Media::IEngineFactory>(CreateEngineFactory());
    auto recorder = engineFactory->CreateRecorderEngine();
    auto obs = std::make_shared<RecorderEngineObs>();
    recorder->SetObs(obs);
    return std::make_unique<TestRecorderImpl>(std::move(recorder));
}

int32_t TestRecorderImpl::Start()
{
    recoder_->SetAudioSource(AudioSourceType::AUDIO_MIC,audioSourceId);
#ifdef VIDEO_SUPPORT
    int32_t videoSourceId= 0;
    recoder_->SetVideoSource(VideoSourceType::VIDEO_SOURCE_SURFACE_YUV,videoSourceId);
    recoder_->SetOutputFormat(OutputFormatType::FORMAT_MPEG_4);
#else
    recorder->SetOutputFormat(OutputFormatType::FORMAT_M4A);
#endif
    auto audSampleRate = AudSampleRate{44100};
    auto audChannel = AudChannel{2};
    auto audBitRate = AudBitRate{320000};
    auto auEncoder = AudEnc{AudioCodecFormat::AAC_LC};

    recoder_->Configure(audioSourceId, audSampleRate);
    recoder_->Configure(audioSourceId, audChannel);
    recoder_->Configure(audioSourceId, audBitRate);
    recoder_->Configure(audioSourceId, auEncoder);
#ifdef VIDEO_SUPPORT
    auto viRectangle = VidRectangle{1920,1080};
    auto viBitRate = VidBitRate{320000};
    auto viFrameRate = VidFrameRate{320000};
    auto viEncoder = VidEnc{VideoCodecFormat::H264};

    recoder_->Configure(videoSourceId, viRectangle);
    recoder_->Configure(videoSourceId, viBitRate);
    recoder_->Configure(videoSourceId, viFrameRate);
    recoder_->Configure(videoSourceId, viEncoder);
#endif
    auto outFilePath = OutFilePath{recoderPath};
    recorder->Configure(DUMMY_SOURCE_ID, outFilePath);
    auto ret = recoder_->Prepare();
    if (ret != 0) {
        MEDIA_LOG_I("prepare error : " PUBLIC_LOG_D32 ,ret);
    }
    return recoder_->Start();
}

int32_t TestRecorderImpl::Pause()
{
    return recoder_->Pause();
}

int32_t TestRecorderImpl::Stop()
{
    return recoder_->Stop();
}

int32_t TestRecorderImpl::Resume()
{
    return recoder_->Resume();
}

// @fixture(tags=recorder)
FIXTURE(TestStdSingleRecoder)
{
    TEST(Test single recorder, and finished automatically)
    {
        int32_t  ret{-1};
        std::unique_ptr<TestRecorder> recorder = TestRecorder::Create();
        ASSERT_EQ(0, recorder->Start());
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
        ASSERT_EQ(0, recorder->Pause());
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        ASSERT_EQ(0, recorder->Resume());
        std::this_thread::sleep_for(std::chrono::milliseconds(5000));
        ASSERT_EQ(0, ret = recorder->Stop());
    }
};

}
#endif