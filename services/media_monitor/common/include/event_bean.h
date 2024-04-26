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

#ifndef I_EVENT_BEAN_H
#define I_EVENT_BEAN_H

#include <map>
#include "media_monitor_info.h"
#include "iremote_proxy.h"

namespace OHOS {
namespace MediaMonitor {

class EventBean {
public:
    EventBean();
    EventBean(ModuleId mId, EventId eId, EventType type);
    ~EventBean() = default;

    void Add(std::string key, int32_t value);
    void Add(std::string key, std::string value);
    void Add(std::string key, uint64_t value);
    void Add(std::string key, float value);

    std::map<std::string, int32_t> GetIntMap();
    std::map<std::string, std::string> GetStringMap();
    std::map<std::string, uint64_t> GetUint64Map();
    std::map<std::string, float> GetFloatMap();

    void UpdateIntMap(std::string key, int32_t value);
    void UpdateStringMap(std::string key, std::string value);
    void UpdateUint64Map(std::string key, uint64_t value);
    void UpdateFloatMap(std::string key, float value);

    int32_t GetIntValue(std::string key);
    std::string GetStringValue(std::string key);
    uint64_t GetUint64Value(std::string key);
    float GetFloatValue(std::string key);

    ModuleId GetModuleId();
    EventId GetEventId();
    EventType GetEventType();

    void SetModuleId(ModuleId mId);
    void SetEventId(EventId eId);
    void SetEventType(EventType type);

    bool WriteToParcel(MessageParcel &parcel);
    void ReadFromParcel(MessageParcel &parcel);

private:
    ModuleId moduleId;
    EventId eventId;
    EventType eventType;
    std::map<std::string, int32_t> intMap;
    std::map<std::string, std::string> stringMap;
    std::map<std::string, uint64_t> uint64Map;
    std::map<std::string, float> floatMap;
};

} // namespace MediaMonitor
} // namespace OHOS

#endif // I_EVENT_BEAN_H