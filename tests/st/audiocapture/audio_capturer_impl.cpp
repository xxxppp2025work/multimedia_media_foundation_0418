/*
 * Copyright (C) 2021 Huawei Device Co., Ltd.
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

#include <iostream>
#include "audio_capturer_impl.h"
#include "audio_errors.h"
#include "errors.h"
#include "util.h"
#include <ctime>

namespace OHOS {
    namespace AudioStandard {
        AudioCapturerImpl::AudioCapturerImpl(std::string pcmPath)
        {
            filePath_ = pcmPath;
            std::string fullPath;
            if (ConvertFullPath(filePath_, fullPath) && !fullPath.empty()) {
                filePath_ = fullPath;
            }
            file_ = fopen(filePath_.c_str(), "rb");
            fseek(file_, 0, SEEK_END);
            audioLength_ = ftell(file_);
            rewind(file_);
        };

        AudioCapturerImpl::~AudioCapturerImpl()
        {
            fclose(file_);
        }

        int32_t AudioCapturerImpl::GetFrameCount(uint32_t& frameCount) const
        {
            frameCount = this->audioLength_;
            return frameCount;
        }

        int32_t AudioCapturerImpl::SetParams(const AudioCapturerParams params)
        {
            audioParams_ = params;
            state_ = CapturerState::CAPTURER_PREPARED;
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::SetCapturerCallback(const std::shared_ptr<AudioCapturerCallback>& callback)
        {
            (void)callback;
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetParams(AudioCapturerParams& params) const
        {
            params = audioParams_;
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetCapturerInfo(AudioCapturerInfo &capturerInfo) const
        {
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetStreamInfo(AudioStreamInfo &streamInfo) const
        {
            return ERR_OK;
        }

        bool AudioCapturerImpl::Start() const
        {
            if (audioLength_ == 0 || audioLength_ < 0) {
                return false;
            }   else {
                state_ = CapturerState::CAPTURER_RUNNING;
                return true;
            }
        }

        int32_t AudioCapturerImpl::Read(uint8_t& buffer, size_t userSize, bool isBlockingRead) const
        {
            size_t ret= fread(&buffer, 1, userSize, file_); // 1 read one byte
            if (ret < 0) {
                std::cout<<"ERR_INVALID_READ"<<std::endl;
                return ERR_ILLEGAL_STATE;
            } else if (ret != userSize) {
                std::cout<<"End of File Reached, Read from the start of file."<<std::endl;
                rewind(file_);
                ret= fread(&buffer, 1, userSize, file_); // 1
                if (ret == userSize) {
                    return (int32_t)ret;
                }
                return ERR_ILLEGAL_STATE;
            } else {
                return (int32_t)ret;
            }
        }

        CapturerState AudioCapturerImpl::GetStatus() const
        {
            return state_;
        }

        bool AudioCapturerImpl::GetAudioTime(Timestamp& timestamp, Timestamp::Timestampbase base) const
        {
            auto clockId = (base == Timestamp::Timestampbase::MONOTONIC) ? CLOCK_MONOTONIC : CLOCK_REALTIME;
            clock_gettime(clockId, &timestamp.time);
            return true;
        }

        bool AudioCapturerImpl::Flush() const
        {
            return true;
        }

        bool AudioCapturerImpl::Pause() const
        {
            state_ = CapturerState::CAPTURER_PAUSED;
            return true;
        }

        bool AudioCapturerImpl::Stop() const
        {
            state_ = CapturerState::CAPTURER_STOPPED;
            return true;
        }

        bool AudioCapturerImpl::Release() const
        {
            state_ = CAPTURER_RELEASED;
            return true;
        }

        int32_t AudioCapturerImpl::GetBufferSize(size_t& bufferSize) const
        {
            bufferSize = 1024;
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetAudioStreamId(uint32_t &sessionID) const
        {
            sessionID = 1;
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::SetCapturerPositionCallback(int64_t markPosition,
                                                               const std::shared_ptr<CapturerPositionCallback> &callback)
        {
            return ERR_OK;
        }
        void AudioCapturerImpl::UnsetCapturerPositionCallback()
        {
        }

        int32_t AudioCapturerImpl::SetCapturerPeriodPositionCallback(int64_t frameNumber,
                                                                     const std::shared_ptr<CapturerPeriodPositionCallback> &callback)
        {
            return ERR_OK;
        }

        void AudioCapturerImpl::UnsetCapturerPeriodPositionCallback()
        {
        }

        int32_t AudioCapturerImpl::SetBufferDuration(uint64_t bufferDuration) const
        {
            return ERR_OK;
        }

        void AudioCapturerImpl::SetApplicationCachePath(const std::string cachePath)
        {
        }

        int32_t AudioCapturerImpl::SetCaptureMode(AudioCaptureMode captureMode) const
        {
            return ERR_OK;
        }

        AudioCaptureMode AudioCapturerImpl::GetCaptureMode() const
        {
            return AudioCaptureMode::CAPTURE_MODE_NORMAL;
        }

        int32_t AudioCapturerImpl::SetCapturerReadCallback(const std::shared_ptr<AudioCapturerReadCallback>& callback)
        {
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetBufferDesc(BufferDesc& bufDesc) const
        {
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::Enqueue(const BufferDesc &bufDesc) const
        {
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::Clear() const
        {
            return ERR_OK;
        }

        int32_t AudioCapturerImpl::GetBufQueueState(BufferQueueState& bufState) const
        {
            return ERR_OK;
        }
    }//namespace AudioStandard
}//namespace OHOS

