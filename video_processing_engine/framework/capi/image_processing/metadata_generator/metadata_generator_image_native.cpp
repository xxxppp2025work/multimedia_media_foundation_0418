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

#include "metadata_generator_image_native.h"
#include "vpe_log.h"

using namespace OHOS;
using namespace OHOS::Media::VideoProcessingEngine;

ImageProcessing_ErrorCode MetadataGeneratorImageNative::InitializeInner()
{
    return AlgoErrorToNdk(MetadataGenerator_.Initialize());
}

ImageProcessing_ErrorCode MetadataGeneratorImageNative::DeinitializeInner()
{
    return AlgoErrorToNdk(MetadataGenerator_.Deinitialize());
}

ImageProcessing_ErrorCode MetadataGeneratorImageNative::GenerateMetadata(sptr<SurfaceBuffer>& srcBuffer)
{
    return AlgoErrorToNdk(MetadataGenerator_.Process(srcBuffer));
}
