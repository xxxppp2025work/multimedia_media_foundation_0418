/*
 * Copyright (c) 2021-2021 Huawei Device Co., Ltd.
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

#include "output_sink.h"
#include <regex>
#include "plugin_wrapper.h"
#include "foundation/log.h"

namespace OHOS {
namespace Media {
namespace Plugin {
OutputSink::OutputSink(uint32_t pkgVer, uint32_t apiVer, std::shared_ptr<OutputSinkPlugin> plugin)
    : Base(pkgVer, apiVer, plugin), outputSink_(std::move(plugin)) {}
Status OutputSink::SetSink(const MediaSink &sink)
{
   int32_t fd = sink.GetSinkFd();
   if (fd == -1) {
       std::string uri = sink.GetSinkUri();
       int32_t len = uri.length();
       if (uri.substr(0,7) == "file://") {
            return outputSink_->SetSink(MediaSink(uri.substr(7,(len-7))));
        } else if (uri.substr(1,1) == ":") {
            return outputSink_->SetSink(MediaSink(uri));
        } else if (uri.substr(0,5) == "fd://") {
            std::string fdString = uri.substr(5,(len-5));
            std::smatch fdUriMatch;
            FALSE_RET_V_MSG_E(std::regex_match(uri, fdUriMatch, std::regex("^fd://(.*)?offset=(.*)&size=(.*)")) ||
                std::regex_match(uri, fdUriMatch, std::regex("^fd://(.*)")),
                Status::ERROR_INVALID_PARAMETER, "Invalid fd uri format: " PUBLIC_LOG_S, uri.c_str());
            int32_t fd = std::stoi(fdUriMatch[1].str());
            return outputSink_->SetSink(MediaSink(fd));
        } else {
            return Status::ERROR_INVALID_DATA;
        }
    } else {
        return outputSink_->SetSink(MediaSink(fd));
    }
}

bool OutputSink::IsSeekable()
{
    return outputSink_->IsSeekable();
}

Status OutputSink::SeekTo(uint64_t offset)
{
    return outputSink_->SeekTo(offset);
}

Status OutputSink::Write(const std::shared_ptr<Buffer>& buffer)
{
    return outputSink_->Write(buffer);
}

Status OutputSink::Flush()
{
    return outputSink_->Flush();
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS