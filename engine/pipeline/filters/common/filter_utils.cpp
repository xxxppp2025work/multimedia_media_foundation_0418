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

#include "filter_utils.h"

namespace OHOS {
namespace Media {
namespace Pipeline {
void DumpBufferToFile(const std::string& fileName, const AVBufferPtr& buffer)
{
    std::ofstream outFile(fileName, std::ios::out | std::ios::binary | std::ios::app | std::ios::ate);
    outFile.write(reinterpret_cast<const char*>(buffer->GetMemory()->GetReadOnlyData()),
                  buffer->GetMemory()->GetSize());
    outFile.close();
}
} // Pipeline
} // Media
} // OHOS