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
#include <chrono>
#include <fcntl.h>
#ifndef WIN32
#include <sys/types.h>
#include <unistd.h>
#endif
#include <math.h>
#include <thread>
#include "helper/test_recorder.hpp"
#include "testngpp/testngpp.hpp"
#include "foundation/log.h"

using namespace OHOS::Media::Test;
FIXTURE(DataDrivenSingleAudioRecorderTestFast)
{
    DATA_PROVIDER(pcmSources, 100,
    DATA_GROUP(AudioRecordSource(std::string(RESOURCE_DIR "/PCM/XXX.pcm"),
               44100, 2, 320000)), std::string(RESOURCE_DIR "/AUDIO_REC_RESULT/XXX_AAC_LC.m4a"));

    // @test(data="pcmSources", tags=fast)
    PTEST((const AudioRecordSource& recordSource, std::string resultPath), Test single audio recorder)
    {
        std::unique_ptr<TestRecorder> recorder = TestRecorder::CreateAudioRecorder();
        ASSERT_EQ(0, recorder->Configure(recordSource));
        ASSERT_EQ(0, recorder->Prepare());
        ASSERT_EQ(0, recorder->Start());
        //OSAL::SleepFor(1000);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        ASSERT_EQ(0, recorder->Pause());
        //OSAL::SleepFor(1000);
        std::this_thread::sleep_for(std::chrono::milliseconds(1000));
        ASSERT_EQ(0, recorder->Resume());
        ASSERT_EQ(0, recorder->Stop());
        // compare record result should be the same as expect resultPath
        // ( if not record whole file, the front part should be the same )
    }
};
