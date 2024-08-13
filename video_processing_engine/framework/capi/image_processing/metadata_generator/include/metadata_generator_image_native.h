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

#ifndef METADATA_GENERATOR_IMAGE_NATIVE_H
#define METADATA_GENERATOR_IMAGE_NATIVE_H

#include "metadata_generator.h"
#include "image_processing_native.h"

namespace OHOS {
namespace Media {
namespace VideoProcessingEngine {
/**
 * Metadata generator interface implementation.
 */
class MetadataGeneratorImageNative : public ImageProcessingNative {
public:
    MetadataGeneratorImageNative() = default;
    virtual ~MetadataGeneratorImageNative() = default;
    MetadataGeneratorImageNative(const MetadataGeneratorImageNative&) = delete;
    MetadataGeneratorImageNative& operator=(const MetadataGeneratorImageNative&) = delete;
    MetadataGeneratorImageNative(MetadataGeneratorImageNative&&) = delete;
    MetadataGeneratorImageNative& operator=(MetadataGeneratorImageNative&&) = delete;

protected:
    ImageProcessing_ErrorCode InitializeInner() final;
    ImageProcessing_ErrorCode DeinitializeInner() final;
    ImageProcessing_ErrorCode GenerateMetadata(sptr<SurfaceBuffer>& srcBuffer) final;

private:
    MetadataGenerator MetadataGenerator_{};
};
} // namespace VideoProcessingEngine
} // namespace Media
} // namespace OHOS

#endif // METADATA_GENERATOR_IMAGE_NATIVE_H