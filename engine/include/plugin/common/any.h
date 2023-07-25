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

#ifndef HISTREAMER_PLUGIN_COMMON_ANY_H
#define HISTREAMER_PLUGIN_COMMON_ANY_H

#if defined(__clang__) || defined(__GNUC__)
#define CPP_STANDARD __cplusplus
#elif defined(_MSC_VER)
#define CPP_STANDARD _MSVC_LANG
#endif
#if CPP_STANDARD >= 201703L
#include <any>
#else
#include "plugin/common/hst_any.h"
#endif
#include "plugin/common/type_cast_ext.h"
#include "securec.h"

namespace OHOS {
namespace Media {
namespace Plugin {
#if CPP_STANDARD >= 201703L
using namespace std;
using Any = any;
#else
using Any = HstAny;
#endif

struct AnyUtils {
    static bool HasValue(const Any& value)
    {
#if CPP_STANDARD >= 201703L
        return value.has_value();
#else
        return value.HasValue();
#endif
    }
    static void Reset(Any& value)
    {
        value = Any{};
    }
};



template<typename T>
bool SameTypeWith(const Any& value, T t) noexcept
{
#if CPP_STANDARD >= 201703L
    try {
        std::any_cast<T>(value);
        return true;
    } catch (...) {
        return false;
    }
#else
    return value.SameTypeWith(typeid(T));
#endif
}

template <typename ValueType>
const ValueType* AnyCast(const Any* operand) noexcept
{
#if CPP_STANDARD >= 201703L
    try {
        return std::any_cast<ValueType>(operand);
    } catch (...) {
        return nullptr;
    }
#else
    return HstAnyCast<ValueType>(operand);
#endif
}

template <typename ValueType>
bool AnyCast(const Any* operand, ValueType& value) noexcept
{
#if CPP_STANDARD >= 201703L
     try {
         value = *std::any_cast<ValueType>(operand);
         return true;
     } catch (...) {
         return false;
     }
#else
     return HstAnyCast<ValueType>(operand, value);
#endif
 }

template <typename ValueType>
ValueType* AnyCast(Any* operand) noexcept
{
#if CPP_STANDARD >= 201703L
    try {
        return std::any_cast<ValueType>(operand);
    } catch (...) {
        return nullptr;
    }
#else
    return HstAnyCast<ValueType>(operand);
#endif
}

template <typename ValueType>
ValueType AnyCast(const Any& other)
{
#if CPP_STANDARD >= 201703L
    return std::any_cast<ValueType>(other);
#else
    return HstAnyCast<ValueType>(other);
#endif
}

template <typename ValueType>
ValueType AnyCast(Any& other)
{
#if CPP_STANDARD >= 201703L
    return std::any_cast<ValueType>(other);
#else
    return HstAnyCast<ValueType>(other);
#endif
}

template <typename ValueType>
ValueType AnyCast(Any&& other)
{
#if CPP_STANDARD >= 201703L
    return std::any_cast<ValueType>(other);
#else
    return HstAnyCast<ValueType>(other);
#endif
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_COMMON_ANY_H
