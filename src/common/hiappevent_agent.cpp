/*
 * Copyright (c) 2025 Huawei Device Co., Ltd.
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

#include <random>
#include "hiappevent_agent.h"
#include "app_event.h"
#include "app_event_processor_mgr.h"
#include "log.h"
#include "media_core.h"

namespace {
    constexpr auto KNAME = "ha_app_event";
    constexpr auto KAPPID = "com_hmos_avplayer";
    constexpr int32_t KTIMEOUT = 90;
    constexpr int32_t KCONDROW = 30;
    constexpr int32_t INVALID_PROCESSOR_ID = -200;
}

namespace OHOS {
namespace Media {

using namespace OHOS::HiviewDFX;
using namespace OHOS::HiviewDFX::HiAppEvent;

int64_t HiAppEventAgent::AddProcessor()
{
    ReportConfig config;
    config.name = KNAME;
    config.appId = KAPPID;
    config.routeInfo = "AUTO";
    config.triggerCond.timeout = KTIMEOUT;
    config.triggerCond.row = KCONDROW;
    config.eventConfigs.clear();
    {
        EventConfig event1;
        event1.domain = "api_diagnostic";
        event1.name = "api_exec_end";
        event1.isRealTime = false;
        config.eventConfigs.push_back(event1);
    }
    {
        EventConfig event2;
        event2.domain = "api_diagnostic";
        event2.name = "api_called_stat";
        event2.isRealTime = true;
        config.eventConfigs.push_back(event2);
    }
    {
        EventConfig event3;
        event3.domain = "api_diagnostic";
        event3.name = "api_called_stat_cnt";
        event3.isRealTime = true;
        config.eventConfigs.push_back(event3);
    }
    return AppEventProcessorMgr::AddProcessor(config);
}

void HiAppEventAgent::Begin()
{
    if (processorId_ == -1) {
        processorId_ = AddProcessor();
    }

    if (processorId_ == INVALID_PROCESSOR_ID) {
        return;
    }
}

void HiAppEventAgent::WriteEndEvent(
    const std::string& transId, const int errCode, const std::string& message, HiviewDFX::HiTraceId traceId)
{
    FALSE_RETURN_NOLOG(errCode != MSERR_OK);
    Event event("AVPlayer", "mediaServiceErrorEvent", OHOS::HiviewDFX::HiAppEvent::BEHAVIOR);
    event.AddParam("trans_id", transId);
    event.AddParam("error_code", errCode);
    event.AddParam("message", message + " fail");
    if (traceId.IsValid()) {
        event.AddParam("traceId", static_cast<int64_t>(traceId.GetChainId()));
    }

    Write(event);
}

std::string HiAppEventAgent::GenerateSecureTransId()
{
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int64_t> dist(0, 1e12);

    return "transId_" + std::to_string(dist(gen));
}

} // namespace Media
} // namespace OHOS
