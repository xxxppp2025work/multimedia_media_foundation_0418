/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#include "inner_api/filter/filter_factory.h"

namespace OHOS {
namespace Media {
FilterFactory& FilterFactory::Instance()
{
    static FilterFactory instance;
    return instance;
}

void FilterFactory::RegisterFilterPriv(const std::string& name, const FilterType type,
    const InstanceGenerator& generator)
{
    if (generator == nullptr) {
        generator = [](const std::string& aliaName) { return std::make_shared<T>(aliaName); };
    }
    auto result = generators.emplace(name, generator);
    if (!result.second) {
        result.first->second = generator;
    }
}

std::shared_ptr<Pipeline::Filter> FilterFactory::CreateFilterPriv(const std::string& filterName, const FilterType type)
{
    auto it = generators.find(filterName);
    if (it != generators.end()) {
        return it->second(filterName, type);
    }
    return nullptr;
}
} // namespace Media
} // namespace OHOS
