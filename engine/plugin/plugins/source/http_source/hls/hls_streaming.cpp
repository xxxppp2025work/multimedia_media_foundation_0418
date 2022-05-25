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
#define HST_LOG_TAG "HlsStreaming"
#include "hls_streaming.h"
#include <mutex>

namespace OHOS {
namespace Media {
namespace Plugin {
namespace HttpPlugin {
void HLSStreaming::FragmentListUpdateLoop()
{
    OSAL::SleepFor(5000); // 5000 how often is playlist updated
    UpdateManifest();
}

void HLSStreaming::ProcessManifest()
{
    auto uri = GetUri();
    Open(uri);
    master_ = std::make_shared<M3U8MasterPlaylist>(playList_, uri);
    currentVariant_ = master_->defaultVariant_;
    if (!master_->isSimple_) {
        UpdateManifest();
    }
}

void HLSStreaming::UpdateManifest()
{
    std::once_flag flag;
    std::call_once(flag, [this](){ Open(currentVariant_->m3u8_->uri_); });
    currentVariant_->m3u8_->Update(playList_);
    auto fragmentList = std::make_shared<BlockingQueue<std::string>>("FragmentList", 50); // 50
    for (auto& file :  currentVariant_->m3u8_->files_) {
        fragmentList->Push(file->uri_);
    }
    callback_->OnFragmentListChanged(fragmentList);
}

void HLSStreaming::SetFragmentListCallback(FragmentListChangeCallback* callback)
{
    callback_ = callback;
}
}
}
}
}