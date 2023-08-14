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

#include "util.h"
#include <climits>

namespace OHOS {
    namespace AudioStandard {
#ifdef WIN32
#include <windows.h>
#include <io.h>

        char *realpath(const char *__restrict name, char *__restrict resolved)
        {
            return _fullpath(resolved, name, PATH_MAX);
        }

#else
#include <unistd.h>
#endif
        bool ConvertFullPath(const std::string& partialPath, std::string& fullPath)
        {
            if (partialPath.empty() || partialPath.length() >= PATH_MAX) {
                return false;
            }
            char tmpPath[PATH_MAX] = {0};
            if (realpath(partialPath.c_str(), tmpPath) == nullptr) {
                return false;
            }
            if (access(tmpPath, F_OK) || access(tmpPath, R_OK)) {
                return false;
            }
            fullPath = tmpPath;
            return true;
        }
    } // namespace AudioStandard
} // namespace OHOS