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

#ifndef HISTREAMER_PIPELINE_DUMP_BUFFER_H
#define HISTREAMER_PIPELINE_DUMP_BUFFER_H

#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <memory>
#include "plugin/plugin_buffer.h"

namespace OHOS {
namespace Media {
#define DUMP_FILE_DIR "/data/local/pipelinedump/"
#define DUMP_BUFFER2LOG_SIZE 10 // Dump first 10 bytes of buffer.

void DumpBufferToFile(std::string para, const std::string& fileName,
    const std::shared_ptr<Plugins::Buffer>& buffer);
void DumpBufferToLog(const char* desc, const std::shared_ptr<Plugins::Buffer>& buffer, uint64_t offset,
    size_t dumpSize);
} // Media
} // OHOS
#endif // HISTREAMER_PIPELINE_DUMP_BUFFER_H
