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

#include "event_bean.h"
#include "media_log.h"
#include "monitor_error.h"

namespace OHOS {
namespace MediaMonitor {

EventBean::EventBean() {}

EventBean::EventBean(ModuleId mId, EventId eId, EventType type)
    : moduleId(mId), eventId(eId), eventType(type) {}

bool EventBean::WriteToParcel(MessageParcel &parcel)
{
    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(moduleId), false, "write moduleId failed");
    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(eventId), false, "write eventId failed");
    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(eventType), false, "write eventId failed");

    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(intMap.size()), false, "write intMap.size() failed");
    for (auto &it : intMap) {
        CHECK_AND_RETURN_RET_LOG(parcel.WriteString(it.first), false, "intMap failed to WriteString for key");
        CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(it.second), false, "intMap failed to WriteInt32 for value");
    }

    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(stringMap.size()), false, "write stringMap.size() failed");
    for (auto &it : stringMap) {
        CHECK_AND_RETURN_RET_LOG(parcel.WriteString(it.first), false, "stringMap failed to WriteString for key");
        CHECK_AND_RETURN_RET_LOG(parcel.WriteString(it.second), false, "stringMap failed to WriteString for value");
    }

    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(uint64Map.size()), false, "write uint64Map.size() failed");
    for (auto &it : uint64Map) {
        CHECK_AND_RETURN_RET_LOG(parcel.WriteString(it.first), false, "uint64Map failed to WriteString for key");
        CHECK_AND_RETURN_RET_LOG(parcel.WriteUint64(it.second), false, "uint64Map failed to WriteInt32 for value");
    }

    CHECK_AND_RETURN_RET_LOG(parcel.WriteInt32(floatMap.size()), false, "write floatMap.size() failed");
    for (auto &it : floatMap) {
        CHECK_AND_RETURN_RET_LOG(parcel.WriteString(it.first), false, "floatMap failed to WriteString for key");
        CHECK_AND_RETURN_RET_LOG(parcel.WriteFloat(it.second), false, "floatMap failed to WriteInt32 for value");
    }

    return true;
}
void EventBean::ReadFromParcel(MessageParcel &parcel)
{
    moduleId = static_cast<ModuleId>(parcel.ReadInt32());
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel moduleId = %{public}d", moduleId);
    eventId = static_cast<EventId>(parcel.ReadInt32());
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel eventId = %{public}d", eventId);
    eventType = static_cast<EventType>(parcel.ReadInt32());
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel eventType = %{public}d", eventType);

    int32_t intMapSize = parcel.ReadInt32();
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel intMapSize = %{public}d", intMapSize);
    for (int32_t index = 0; index < intMapSize; index++) {
        std::string key = parcel.ReadString();
        int32_t value = parcel.ReadInt32();
        Add(key, value);
        MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel intMap index %{public}d, key %{public}s, value %{public}d",
            index, key.c_str(), value);
    }

    int32_t stringMapSize = parcel.ReadInt32();
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel stringMapSize = %{public}d", stringMapSize);
    for (int32_t index = 0; index < stringMapSize; index++) {
        std::string key = parcel.ReadString();
        std::string value = parcel.ReadString();
        Add(key, value);
        MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel stringMapSize index %{public}d, key %{public}s, value %{public}s",
            index, key.c_str(), value.c_str());
    }

    int32_t uint64MapSize = parcel.ReadInt32();
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel uintMapSize = %{public}d", uint64MapSize);
    for (int32_t index = 0; index < uint64MapSize; index++) {
        std::string key = parcel.ReadString();
        uint64_t value = parcel.ReadUint64();
        Add(key, value);
        MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel uint64Map index %{public}d, key %{public}s, value %{public}ju",
            index, key.c_str(), value);
    }

    int32_t floatMapSize = parcel.ReadInt32();
    MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel floatMapSize = %{public}d", floatMapSize);
    for (int32_t index = 0; index < floatMapSize; index++) {
        std::string key = parcel.ReadString();
        float value = parcel.ReadFloat();
        Add(key, value);
        MEDIA_INFO_LOG("lyq,EventBean::ReadFromParcel floatMap index %{public}d, key %{public}s, value %{public}f",
            index, key.c_str(), value);
    }
}

void EventBean::Add(std::string key, int32_t value)
{
    intMap.emplace(key, value);
}

void EventBean::Add(std::string key, std::string value)
{
    stringMap.emplace(key, value);
}

void EventBean::Add(std::string key, uint64_t value)
{
    uint64Map.emplace(key, value);
}

void EventBean::Add(std::string key, float value)
{
    floatMap.emplace(key, value);
}

std::map<std::string, int32_t> EventBean::GetIntMap()
{
    return intMap;
}

std::map<std::string, std::string> EventBean::GetStringMap()
{
    return stringMap;
}

std::map<std::string, uint64_t> EventBean::GetUint64Map()
{
    return uint64Map;
}

std::map<std::string, float> EventBean::GetFloatMap()
{
    return floatMap;
}

ModuleId EventBean::GetModuleId()
{
    return moduleId;
}
EventId EventBean::GetEventId()
{
    return eventId;
}

EventType EventBean::GetEventType()
{
    return eventType;
}

void EventBean::SetModuleId(ModuleId mId)
{
    moduleId = mId;
}

void EventBean::SetEventId(EventId eId)
{
    eventId = eId;
}

void EventBean::SetEventType(EventType type)
{
    eventType = type;
}

int32_t EventBean::GetIntValue(std::string key)
{
    if (intMap.find(key) != intMap.end()) {
        return intMap.find(key)->second;
    } else {
        return -1;
    }
}

std::string EventBean::GetStringValue(std::string key)
{
    if (stringMap.find(key) != stringMap.end()) {
        return stringMap.find(key)->second;
    } else {
        return "";
    }
}

uint64_t EventBean::GetUint64Value(std::string key)
{
    if (uint64Map.find(key) != uint64Map.end()) {
        return uint64Map.find(key)->second;
    } else {
        return 0;
    }
}

float EventBean::GetFloatValue(std::string key)
{
    if (floatMap.find(key) != floatMap.end()) {
        return floatMap.find(key)->second;
    } else {
        return 0;
    }
}

void EventBean::UpdateIntMap(std::string key, int32_t value)
{
    if (intMap.find(key) != intMap.end()) {
        intMap[key] = value;
    }
}

void EventBean::UpdateStringMap(std::string key, std::string value)
{
    if (stringMap.find(key) != stringMap.end()) {
        stringMap[key] = value;
    }
}

void EventBean::UpdateUint64Map(std::string key, uint64_t value)
{
    if (uint64Map.find(key) != uint64Map.end()) {
        uint64Map[key] = value;
    }
}

void EventBean::UpdateFloatMap(std::string key, float value)
{
    if (floatMap.find(key) != floatMap.end()) {
        floatMap[key] = value;
    }
}
} // namespace MediaMonitor
} // namespace OHOS