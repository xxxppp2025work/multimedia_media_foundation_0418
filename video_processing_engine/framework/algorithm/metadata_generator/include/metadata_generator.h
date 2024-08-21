/*
 * Copyright (c) 2024 Huawei Device Co., Ltd.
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
#ifndef VPE_ALG_METADATA_GENERATOR_H
#define VPE_ALG_METADATA_GENERATOR_H

#include "refbase.h"
#include "surface_buffer.h"
#include "algorithm_types.h"

namespace OHOS {
namespace Media {
namespace VideoProcessingEngine {
class MetadataGenerator {
public:
    MetadataGenerator() = default;
    virtual ~MetadataGenerator() = default;
    MetadataGenerator(const MetadataGenerator&) = delete;
    MetadataGenerator& operator=(const MetadataGenerator&) = delete;
    MetadataGenerator(MetadataGenerator&&) = delete;
    MetadataGenerator& operator=(MetadataGenerator&&) = delete;

    AlgoErrorCode Initialize();
    AlgoErrorCode Deinitialize();
    AlgoErrorCode Process(sptr<SurfaceBuffer>& srcBuffer);

private:
    mutable std::mutex lock_{};
    // Guarded by lock_ begin
    bool isInitialized_{false};
};
} // VideoProcessingEngine
} // Media
} // OHOS

#endif // VPE_ALG_METADATA_GENERATOR_H
