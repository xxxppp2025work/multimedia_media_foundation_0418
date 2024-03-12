/*
 * Copyright (c) 2024-2024 Huawei Device Co., Ltd.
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

#include <cstdio>
#include <cstring>
#include <sstream>
#include <dirent.h>
#include "common/log.h"
#include "osal/utils/dump_buffer.h"
#include "parameter.h"
#include "osal/filesystem/file_system.h"

namespace OHOS {
namespace Media {
std::map<std::string, FILE*> allDumpFileFds;

void DumpBufferToFile(std::string para, const std::string& fileName, const std::shared_ptr<Plugins::Buffer>& buffer)
{
    char inPutDumpParaStr[10] = {0};  // 10
    auto res = GetParameter(para.c_str(), "", inPutDumpParaStr, sizeof(inPutDumpParaStr));
    if (res <= 0) {
        MEDIA_LOG_I("no dump para.");
        return;
    }
    std::stringstream valueStr;
    std::string dumpPara;
    valueStr << inPutDumpParaStr;
    valueStr >> dumpPara;
    if (dumpPara.empty()) {
        MEDIA_LOG_I("dumpPara is empty.");
        return;
    }
    size_t bufferSize = buffer->GetMemory()->GetSize();
    FALSE_RETURN(bufferSize != 0);
    if (dumpPara != "w" && dumpPara != "a") {
        MEDIA_LOG_I("dumpPara is invalid.");
        return;
    }
    std::string mode = dumpPara + "b+";
    auto iter = allDumpFileFds.find(fileName);
    if (!FileSystem::IsExists(DUMP_FILE_DIR + fileName) || iter == allDumpFileFds.end()
        || allDumpFileFds.find(fileName)->second == nullptr) {
        allDumpFileFds.insert({fileName, std::fopen(std::string(DUMP_FILE_DIR + fileName).c_str(), mode.c_str())});
    }
    if (buffer->GetMemory()->GetReadOnlyData() == nullptr) {
        MEDIA_LOG_I("data is null.");
        return;
    }
    if (allDumpFileFds.find(fileName)->second == nullptr) {
        MEDIA_LOG_I("data is null.");
        return;
    }
    (void)fwrite(reinterpret_cast<const char*>(buffer->GetMemory()->GetReadOnlyData()),
        1, bufferSize, allDumpFileFds.find(fileName)->second);
}

void DumpBufferToLog(const char* desc, const std::shared_ptr<Plugins::Buffer>& buffer, uint64_t offset,
    size_t dumpSize)
{
    FALSE_RETURN_MSG(buffer && (!buffer->IsEmpty()),  PUBLIC_LOG_S " Buffer(null or empty)", desc);
    size_t bufferSize = buffer->GetMemory()->GetSize();
    size_t realDumpSize = std::min(dumpSize, bufferSize);
    realDumpSize = std::min(realDumpSize, static_cast<size_t>(DUMP_BUFFER2LOG_SIZE)); // max DUMP_BUFFER2LOG_SIZE bytes
    char tmpStr[2 * DUMP_BUFFER2LOG_SIZE + 10] = {0}; // 字符串长度是打印的buffer长度的2倍 + 1 (字符串结束符)
    char* dstPtr = tmpStr;
    int len;
    const uint8_t* p = buffer->GetMemory()->GetReadOnlyData();
    for (size_t i = 0; i < realDumpSize; i++) {
        len = snprintf_s(dstPtr, 3, 2, "%02x", p[i]); // max write 3 bytes, string len 2
        FALSE_RETURN_MSG(len > 0 && len <= 2, "snprintf_s returned unexpected value " PUBLIC_LOG_D32, len); // max len 2
        dstPtr += len;
    }
    MEDIA_LOG_I(PUBLIC_LOG_S " Buffer(offset " PUBLIC_LOG_D64 ", size " PUBLIC_LOG_ZU ", capacity "
        PUBLIC_LOG_ZU ") : " PUBLIC_LOG_S, desc, offset, bufferSize, buffer->GetMemory()->GetCapacity(), tmpStr);
}
} // Media
} // OHOS