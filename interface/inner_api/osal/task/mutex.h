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

#ifndef HISTREAMER_FOUNDATION_OSAL_MUTEX_H
#define HISTREAMER_FOUNDATION_OSAL_MUTEX_H

#include <memory>

namespace OHOS {
namespace Media {
namespace OSAL {

class MutexNative;

class Mutex {
public:
    Mutex();

    virtual ~Mutex();

    Mutex(const Mutex&) = delete;

    Mutex operator=(const Mutex&) = delete;

    void Lock();

    bool TryLock();

    void Unlock();

private:
    MutexNative* native_ {nullptr};
    bool created_;
    friend class ConditionVariable;
};
} // namespace OSAL
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_FOUNDATION_OSAL_MUTEX_H
