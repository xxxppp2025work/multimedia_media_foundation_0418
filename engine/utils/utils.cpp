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

#include "utils.h"
#include <sys/stat.h>
#include "log.h"

namespace OHOS {
namespace Media {
size_t GetFileSize(const char* fileName)
{
    size_t fileSize = 0;
    if (fileName != nullptr) {
        struct stat fileStatus {};
        if (stat(fileName, &fileStatus) == 0) {
            fileSize = static_cast<size_t>(fileStatus.st_size);
        }
    }
    return fileSize;
}

void DumpBuffer(const char* desc, const AVBufferPtr& buffer, uint64_t offset, size_t size) {
    size_t dumpSize = std::min(size, buffer->GetMemory()->GetSize());
    dumpSize = std::min(dumpSize, static_cast<size_t>(10)); // max 10 bytes
    char tmpHeadStr[30] = {0}; // 30
    char* dstPtr = tmpHeadStr;
    const uint8_t* p = buffer->GetMemory()->GetReadOnlyData();
    for (int i = 0; i < dumpSize; i++) {
        dstPtr += snprintf_s(dstPtr, 3, 2, "%02x", p[i]); // 3, 2
    }
    MEDIA_LOG_I("%" PUBLIC_LOG_S " Buffer(offset %" PUBLIC_LOG_D64 ", size %" PUBLIC_LOG_D32 ") head: %" PUBLIC_LOG_S,
                desc, offset, buffer->GetMemory()->GetSize(), tmpHeadStr);

    char tmpEndStr[30] = {0};
    dstPtr = tmpEndStr;
    for(int i = size - 1; i > size-dumpSize; i--) {
        dstPtr += snprintf_s(dstPtr, 3, 2, "%02x", p[i]);
    }
    MEDIA_LOG_I("%" PUBLIC_LOG_S " Buffer(offset %" PUBLIC_LOG_D64 ", size %" PUBLIC_LOG_D32 ") end: %" PUBLIC_LOG_S,
                desc, offset, buffer->GetMemory()->GetSize(), tmpEndStr);
}
} // namespace Media
} // namespace OHOS