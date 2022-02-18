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

#ifndef HISTREAMER_PIPELINE_FILTER_UTILS_H
#define HISTREAMER_PIPELINE_FILTER_UTILS_H

#include "utils/type_define.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
#ifdef DUMP_BUFFER2FILE
#define DUMP_BUFFER2FILE_FUNC(fileName, buffer) OHOS::Media::Pipeline::DumpBufferToFile(fileName, buffer)
#else
#define DUMP_BUFFER2FILE_FUNC(fileName, buffer)
#endif

std::string GetDumpFileDir();
void DumpBufferToFile(const std::string fileName, const std::shared_ptr<Plugin::Buffer>& buffer);
void PrepareDumpDir();

} // Pipeline
} // Media
} // OHOS
#endif //HISTREAMER_PIPELINE_FILTER_UTILS_H
