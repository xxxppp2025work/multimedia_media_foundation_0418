/*
 * Copyright (c) 2021-2024 Huawei Device Co., Ltd.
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

#include "media_log.h"
#include "media_monitor_manager.h"
#include "monitor_error.h"
#include "media_monitor_client.h"
#include "iservice_registry.h"
#include "system_ability_definition.h"
#include "media_monitor_death_recipient.h"


namespace OHOS {
namespace MediaMonitor {

using namespace std;

static sptr<IMediaMonitor> g_mmProxy = nullptr;
mutex g_mmProxyMutex;

const sptr<IMediaMonitor> GetMediaMonitorManagerProxy()
{
    MEDIA_DEBUG_LOG("Start to get media monitor manager proxy.");
    lock_guard<mutex> lock(g_mmProxyMutex);

    if (g_mmProxy == nullptr) {
        auto smmgr = SystemAbilityManagerClient::GetInstance().GetSystemAbilityManager();
        CHECK_AND_RETURN_RET_LOG(smmgr != nullptr, nullptr, "smmgr init failed.");

        sptr<IRemoteObject> object = smmgr->GetSystemAbility(SUBSYS_MEDIA_MONITOR_SYS_ABILITY_ID_BEGIN);
        CHECK_AND_RETURN_RET_LOG(object != nullptr, nullptr, "Object is NULL.");

        g_mmProxy = iface_cast<IMediaMonitor>(object);
        CHECK_AND_RETURN_RET_LOG(g_mmProxy != nullptr, nullptr, "Init g_mmProxy is NULL.");

        MEDIA_INFO_LOG("Init g_mmProxy is assigned.");
        pid_t pid = 0;
        sptr<MediaMonitorDeathRecipient> deathRecipient = new(std::nothrow) MediaMonitorDeathRecipient(pid);
        if (deathRecipient != nullptr) {
            deathRecipient->SetNotifyCb(std::bind(&MediaMonitorManager::MediaMonitorDied,
                std::placeholders::_1));
            MEDIA_INFO_LOG("Register media monitor death recipient");
            bool result = object->AddDeathRecipient(deathRecipient);
            if (!result) {
                MEDIA_ERR_LOG("failed to add deathRecipient");
            }
        }
    }

    const sptr<IMediaMonitor> gmmp = g_mmProxy;
    return gmmp;
}

void MediaMonitorManager::MediaMonitorDied(pid_t pid)
{
    MEDIA_INFO_LOG("MediaMonitorManager MediaMonitorDied");
        if (g_mmProxy == nullptr) {
        MEDIA_INFO_LOG("media monitor has already died!");
        return;
    }
    lock_guard<mutex> lock(g_mmProxyMutex);
    g_mmProxy = nullptr;
}

void MediaMonitorManager::WriteLogMsg(std::shared_ptr<EventBean> &bean)
{
    MEDIA_DEBUG_LOG("MediaMonitorManager WriteLogMsg");
    sptr<IMediaMonitor> gamp = GetMediaMonitorManagerProxy();
    if (gamp == nullptr) {
        MEDIA_ERR_LOG("gamp is nullptr.");
        return;
    }
    gamp->WriteLogMsg(bean);
}

void MediaMonitorManager::GetAudioRouteMsg(std::map<PerferredType, shared_ptr<MonitorDeviceInfo>> &perferredDevices)
{
    MEDIA_DEBUG_LOG("MediaMonitorManager WriteLogMsg");
    sptr<IMediaMonitor> gamp = GetMediaMonitorManagerProxy();
    if (gamp == nullptr) {
        MEDIA_ERR_LOG("gamp is nullptr.");
        return;
    }
    gamp->GetAudioRouteMsg(perferredDevices);
}

} // namespace MediaMonitor
} // namespace OHOS