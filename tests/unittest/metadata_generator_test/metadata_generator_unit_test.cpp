/*
 * Copyright (C) 2023 Huawei Device Co., Ltd.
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

#include <gtest/gtest.h>
#include <string>
#include <cstdlib>
#include <iostream>
#include "image_processing.h"
#include "image_processing_types.h"
#include "image_processing_native.h"
#include "image_processing_impl.h"
#include "metadata_generator.h"
#include "v1_0/cm_color_space.h"
#include "v1_0/hdr_static_metadata.h"
#include "v1_0/buffer_handle_meta_key_type.h"
#include "surface_buffer.h"
#include "securec.h"

using namespace std;
using namespace testing::ext;
using namespace OHOS;
using namespace OHOS::Media;
using namespace VideoProcessingEngine;
using namespace HDI::Display::Graphic::Common::V1_0;
MetadataGenerator metadataGenerator_;
constexpr uint32_t DEFAULT_WIDTH = 1920;
constexpr uint32_t DEFAULT_HEIGHT = 1080;
constexpr CM_ColorSpaceInfo INPUT_COLORSPACE_INFO = {
    COLORPRIMARIES_BT2020, TRANSFUNC_PQ, MATRIX_BT2020, RANGE_FULL
};

namespace OHOS {
namespace Media {
namespace MetaFuncUT {
class MetadataGeneratorUnitTest : public testing::Test {
public:
    static void SetUpTestCase(void);

    static void TearDownTestCase(void);

    void SetUp(void);

    void TearDown(void);
};

void MetadataGeneratorUnitTest::SetUpTestCase(void) {}

void MetadataGeneratorUnitTest::TearDownTestCase(void) {}

void MetadataGeneratorUnitTest::SetUp(void)
{
    std::cout << "[SetUp]: SetUp!!!, test: ";
}

void MetadataGeneratorUnitTest::TearDown(void)
{
    std::cout << "[TearDown]: over!!!" << std::endl;
}

void SetMetadata(sptr<SurfaceBuffer> &buffer, uint32_t value)
{
    std::vector<uint8_t> metadata;
    metadata.resize(sizeof(value));
    errno_t ret = memcpy_s(metadata.data(), metadata.size(), &value, sizeof(value));
    if (ret != EOK) {
        return;
    }
    buffer->SetMetadata(ATTRKEY_HDR_METADATA_TYPE, metadata);
}

GSError SetMetadata(sptr<SurfaceBuffer> &buffer, const CM_ColorSpaceInfo &colorSpaceInfo)
{
    std::vector<uint8_t> info;
    info.resize(sizeof(CM_ColorSpaceInfo));
    errno_t ret = memcpy_s(info.data(), info.size(), &colorSpaceInfo, sizeof(CM_ColorSpaceInfo));
    if (ret != EOK) {
        return;
    }
    buffer->SetMetadata(ATTRKEY_COLORSPACE_INFO, info);
}

// normal test
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_01, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_HEIGHT;
    inputCfg.height = DEFAULT_WIDTH;
    inputCfg.strideAlignment = 32;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    if (GSERROR_OK != input->Alloc(inputCfg)) {
        std::cout << "surface buffer alloc failed" << std::endl;
    }
    SetMetadata(input, INPUT_COLORSPACE_INFO);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid width
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_02, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = 10000;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    SetMetadata(input, INPUT_COLORSPACE_INFO);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid height
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_03, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = 10000;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    SetMetadata(input, INPUT_COLORSPACE_INFO);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid format1
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_04, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    CM_ColorSpaceInfo info = {COLORPRIMARIES_SRGB, TRANSFUNC_PQ, MATRIX_BT2020, RANGE_FULL};
    SetMetadata(input, info);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid format2
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_05, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    CM_ColorSpaceInfo info = {COLORPRIMARIES_BT2020, TRANSFUNC_HLG, MATRIX_BT2020, RANGE_FULL};
    SetMetadata(input, info);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid format3
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_06, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    CM_ColorSpaceInfo info = {COLORPRIMARIES_BT2020, TRANSFUNC_PQ, MATRIX_BT709, RANGE_FULL};
    SetMetadata(input, info);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid format4
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_07, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    CM_ColorSpaceInfo info = {COLORPRIMARIES_BT2020, TRANSFUNC_PQ, MATRIX_BT2020, RANGE_LIMITED};
    SetMetadata(input, info);
    SetMetadata(input, CM_METADATA_NONE);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid metadata type
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_08, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    BufferRequestConfig inputCfg;
    inputCfg.width = DEFAULT_WIDTH;
    inputCfg.height = DEFAULT_HEIGHT;
    inputCfg.strideAlignment = DEFAULT_WIDTH;
    inputCfg.usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA | BUFFER_USAGE_HW_RENDER;
    inputCfg.format = GRAPHIC_PIXEL_FMT_YCBCR_P010;
    input->Alloc(inputCfg);
    SetMetadata(input, INPUT_COLORSPACE_INFO);
    SetMetadata(input, CM_VIDEO_HDR10);
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

// invalid SurfaceBuffer
HWTEST_F(MetadataGeneratorUnitTest, MetadataTest_09, TestSize.Level1)
{
    sptr<SurfaceBuffer> input = SurfaceBuffer::Create();
    AlgoErrorCode ret;
    ret = metadataGenerator_.Initialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Process(input);
    EXPECT_NE(ret, ALGO_SUCCESS);
    ret = metadataGenerator_.Deinitialize();
    EXPECT_EQ(ret, ALGO_SUCCESS);
}

} // namespace MetaFuncUT
} // namespace Media
} // namespace OHOS
