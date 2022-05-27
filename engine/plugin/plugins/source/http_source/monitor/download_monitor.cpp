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
#define HST_LOG_TAG "DownloadMonitor"

#include "download_monitor.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace HttpPlugin {
DownloadMonitor::DownloadMonitor(std::shared_ptr<MediaDownloader> downloader) : downloader_(std::move(downloader))
{
}

bool DownloadMonitor::Open(const std::string& url)
{
    return downloader_->Open(url);
}

void DownloadMonitor::Close()
{
    downloader_->Close();
}

bool DownloadMonitor::Read(unsigned char* buff, unsigned int wantReadLength,
                               unsigned int& realReadLength, bool& isEos)
{
    bool ret = downloader->Read(buff, wantReadLength, realReadLength, isEos);
    // lastReadTime_ = Time.now();
    return ret;
}

bool DownloadMonitor::Seek(int offset)
{
    return downloader->Seek(offset);
}

size_t DownloadMonitor::GetContentLength() const
{
    return downloader->GetFileContentLength();
}

double DownloadMonitor::GetDuration() const
{
    return downloader->GetDuration();
}

bool DownloadMonitor::IsStreaming() const
{
    return downloader->IsStreaming();
}

void DownloadMonitor::SetCallback(Callback* cb)
{
    downloader->SetCallback(cb);
}
}
}
}
}