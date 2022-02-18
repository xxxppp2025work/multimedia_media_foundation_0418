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

#include <cstdio>
#include <direct.h>
#include <dirent.h>
#include "dump_buffer.h"
#include "foundation/log.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
#ifndef DUMP_FILE_DIR
#define DUMP_FILE_DIR ""
#endif
std::string GetDumpFileDir() {
    auto rootDir = std::string(DUMP_FILE_DIR);
    std::string dumpFileDir =
            rootDir.empty() ? "histreamer_dump_files/" : rootDir + "/histreamer_dump_files/";
    return dumpFileDir;
}

void DumpBufferToFile(const std::string fileName, const std::shared_ptr<Plugin::Buffer>& buffer)
{
    FILE* filePtr;
    errno_t error;
    const char* filePath = (GetDumpFileDir() + fileName).c_str();
    error = fopen_s(&filePtr, filePath, "ab+");
    if (error != 0){
        return;
    }

    if (buffer->GetMemory()->GetSize() == 0) {
        return;
    }
    fwrite(reinterpret_cast<const char*>(buffer->GetMemory()->GetReadOnlyData()),
           buffer->GetMemory()->GetSize(),
           1,
           filePtr);

    fclose(filePtr);
}

void RemoveFilesInDir(const std::string& path) {
    DIR *directory;
    struct dirent *info;
    if ((directory = opendir(path.c_str())) != nullptr) {
        while ((info = readdir(directory)) != nullptr) {
            if (strcmp(info->d_name, ".") == 0 || strcmp(info->d_name, "..") == 0) {
                continue;
            }
            std::string fullPath = path + info->d_name;
            remove(fullPath.c_str());
        }
        closedir(directory);
    }
}

void PrepareDumpDir()
{
    const char* fileDir = GetDumpFileDir().c_str();
    if (access(fileDir, 0) == 0) { // 目录存在
        RemoveFilesInDir(fileDir);
    } else {
        _mkdir(fileDir);
    }
}
} // Pipeline
} // Media
} // OHOS