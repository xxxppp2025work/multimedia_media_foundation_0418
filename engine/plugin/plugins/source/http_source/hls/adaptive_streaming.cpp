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
#define HST_LOG_TAG "AdaptiveStreaming"
#include "adaptive_streaming.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace HttpPlugin {
AdaptiveStreaming::AdaptiveStreaming(const std::string &url)
    :uri_(url)
{
    playListBuffer_ = std::make_shared<RingBuffer>(5*1024);
    playListBuffer_->Init();
    playListDownloader_ = std::make_shared<Downloader>();

}

AdaptiveStreaming::AdaptiveStreaming()
{

}

AdaptiveStreaming::~AdaptiveStreaming()
{

}

std::string AdaptiveStreaming::GetPlaylist(const std::string &url)
{
    using namespace std::placeholders;
    playListRequest_ = std::make_shared<DownloadRequest>(url,
                                                         std::bind(&AdaptiveStreaming::SavePlayListData, this, _1, _2, _3),
                                                         std::bind(&AdaptiveStreaming::OnDownloadPlayListStatus, this, _1, _2));
    playListDownloader_->Download(playListRequest_, -1);
    playListDownloader_->Start();

    while (!playListRequest_->IsEos()) {
        OSAL::SleepFor(200);
    }

    char t[5*1024] ={0};
    int size = playListBuffer_->GetSize();
    int read = playListBuffer_->ReadBuffer(t,size,2);

    std::string playlist(t);

    return playlist;
}

void AdaptiveStreaming::SavePlayListData(uint8_t* data, uint32_t len, int64_t offset)
{
    playListBuffer_->WriteBuffer(data, len, offset);

}

void AdaptiveStreaming::OnDownloadPlayListStatus(DownloadStatus status, int32_t code)
{
    MEDIA_LOG_I("OnDownloadStatus " PUBLIC_LOG_D32, status);
    switch (status) {
        case DownloadStatus::FINISHED:
            //isEos_ = true;
            break;
        case DownloadStatus::CLIENT_ERROR:
            MEDIA_LOG_I("Send http client error, code " PUBLIC_LOG_D32, code);
            //callback_->OnEvent({PluginEventType::CLIENT_ERROR, {code}, "http"});
            break;
        case DownloadStatus::SERVER_ERROR:
            MEDIA_LOG_I("Send http server error, code " PUBLIC_LOG_D32, code);
            //callback_->OnEvent({PluginEventType::SERVER_ERROR, {code}, "http"});
            break;
        default:
            MEDIA_LOG_E("Unknown download status.");
    }
}

}
}
}
}