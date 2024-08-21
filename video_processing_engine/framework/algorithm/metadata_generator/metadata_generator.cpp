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

#include "metadata_generator.h"
#include <vector>
#include "v1_0/cm_color_space.h"
#include "v1_0/hdr_static_metadata.h"
#include "v1_0/buffer_handle_meta_key_type.h"
#include "vpe_log.h"

using namespace OHOS;
using namespace OHOS::Media::VideoProcessingEngine;
using namespace HDI::Display::Graphic::Common::V1_0;
constexpr int VPE_MAX_IMAGE_SIZE = 7680;
constexpr int VPE_MAX_10BIT_VALUE = 1023;
constexpr int VPE_10BIT_VALUE_OFFSET = 6;

#define CHECK_AND_RETURN_RET_LOG(cond, ret, fmt, ...) \
    do {                                              \
        if (!(cond)){                                 \
            VPE_LOGE(fmt, ##__VA_ARGS__);             \
            return ret;                               \
        }                                             \
    } while (0)

AlgoErrorCode MetadataGenerator::Initialize()
{
    std::lock_guard<std::mutex> lock(lock_);
    if (isInitialized_) {
        VPE_LOGW("Already init!");
        return ALGO_ERROR_OPERATION_NOT_PERMITTED;
    }

    isInitialized_ = true;
    return ALGO_SUCCESS;
}

AlgoErrorCode MetadataGenerator::Deinitialize()
{
    std::lock_guard<std::mutex> lock(lock_);
    if (!isInitialized_) {
        VPE_LOGW("Already deinit!");
        return ALGO_ERROR_OPERATION_NOT_PERMITTED;
    }

    isInitialized_ = false;
    return ALGO_SUCCESS;
}

void CalHist(sptr<SurfaceBuffer> &srcBuffer, double *maxGray, double *avgGray)
{
    unsigned short *ptr = static_cast<unsigned short *>(srcBuffer->GetVirAddr());
    int stride = static_cast<int>(srcBuffer->GetStride()) / 2; // 10bit use 2 bit
    int height = static_cast<int>(srcBuffer->GetHeight());
    int width = static_cast<int>(srcBuffer->GetWidth());
    long long sumGray = 0;
    for (int i = 0; i < height; i++) {
        for (int j = 0; j < width; j++) {
            if (static_cast<double>(*ptr) > *maxGray) {
                *maxGray = *ptr;
            }
            sumGray += *ptr;
            ptr++;
        }
        ptr += (stride - width);
    }
    *avgGray = static_cast<double>
        (sumGray >> VPE_10BIT_VALUE_OFFSET) / static_cast<double>(height) / static_cast<double>(width);
    *avgGray /= static_cast<double>(VPE_MAX_10BIT_VALUE);
    *maxGray /= static_cast<double>(VPE_MAX_10BIT_VALUE << VPE_10BIT_VALUE_OFFSET);
}

double GrayClip(double value, double min, double max)
{
    value = std::max(value, min);
    value = std::min(value, max);
    return value;
}

double PQforward(double value)
{
    double m1 = (2610.0) / (4096.0 * 4.0);
    double m2 = (2523.0 * 128.0) / 4096.0;
    double c1 = (3424.0) / 4096.0;
    double c2 = (2413.0 * 32.0) / 4096.0;
    double c3 = (2392.0 * 32.0) / 4096.0;
    value = GrayClip(value, 0.0, 1.0);
    double tmp = pow(value, 1.0 / m2);
    tmp = std::max(tmp - c1, 0.0) / (c2 - c3 * tmp);
    return pow(tmp, 1.0 / m1);
}

AlgoErrorCode GetSurfaceBufferInfo(const sptr<SurfaceBuffer> &buffer, CM_ColorSpaceInfo &colorSpaceInfo,
    CM_HDR_Metadata_Type &metadataType)
{
    CHECK_AND_RETURN_RET_LOG(nullptr != buffer, ALGO_ERROR_INVALID_PARAMETER, "input surfacebuffer is null");
    std::vector<uint8_t> vec;
    int32_t err = buffer->GetMetadata(ATTRKEY_COLORSPACE_INFO, vec);
    CHECK_AND_RETURN_RET_LOG(GSERROR_OK == err, ALGO_ERROR_INVALID_VALUE, "get colorspace info fail!");
    errno_t ret = memcpy_s(&colorSpaceInfo, sizeof(colorSpaceInfo), vec.data(), vec.size());
    CHECK_AND_RETURN_RET_LOG(EOK == ret, ALGO_ERROR_UNKNOWN, "memcpy fail!");
    vec.clear();
    err = buffer->GetMetadata(ATTRKEY_HDR_METADATA_TYPE, vec);
    CHECK_AND_RETURN_RET_LOG(GSERROR_OK == err, ALGO_ERROR_INVALID_VALUE, "get metadata type fail!");
    ret = memcpy_s(&metadataType, sizeof(metadataType), vec.data(), vec.size());
    CHECK_AND_RETURN_RET_LOG(EOK == ret, ALGO_ERROR_UNKNOWN, "memcpy fail!");
    return ALGO_SUCCESS;
}

AlgoErrorCode CheckParameter(sptr<SurfaceBuffer> &srcBuffer)
{
    AlgoErrorCode ret;
    CM_ColorSpaceInfo colorSpaceInfo;
    CM_HDR_Metadata_Type metadataType;
    ret = GetSurfaceBufferInfo(srcBuffer, colorSpaceInfo, metadataType);
    CHECK_AND_RETURN_RET_LOG(ALGO_SUCCESS == ret, ret, "get surfacebuffer info fail");
    CHECK_AND_RETURN_RET_LOG(colorSpaceInfo.primaries == COLORPRIMARIES_BT2020, ALGO_ERROR_INVALID_VALUE,
        "input surfacebuffer primaries error, need COLORPRIMARIES_BT2020");
    CHECK_AND_RETURN_RET_LOG(colorSpaceInfo.transfunc == TRANSFUNC_PQ, ALGO_ERROR_INVALID_VALUE,
        "input surfacebuffer transfunc error, need TRANSFUNC_PQ");
    CHECK_AND_RETURN_RET_LOG(colorSpaceInfo.matrix == MATRIX_BT2020, ALGO_ERROR_INVALID_VALUE,
        "input surfacebuffer matrix error, need MATRIX_BT2020");
    CHECK_AND_RETURN_RET_LOG(colorSpaceInfo.range == RANGE_FULL, ALGO_ERROR_INVALID_VALUE,
        "input surfacebuffer range error, need RANGE_FULL");
    bool metadataValid = (metadataType == CM_METADATA_NONE);
    metadataValid |= (metadataType == CM_IMAGE_HDR_VIVID_SINGLE);
    metadataValid |= (metadataType == CM_IMAGE_HDR_ISO_SINGLE);
    CHECK_AND_RETURN_RET_LOG(metadataValid, ALGO_ERROR_INVALID_VALUE,
        "input surfacebuffer metadata type error");
    CHECK_AND_RETURN_RET_LOG(srcBuffer->GetFormat() == GRAPHIC_PIXEL_FMT_YCBCR_P010, ALGO_ERROR_INVALID_VALUE,
        "input format is not support, need GRAPHIC_PIXEL_FMT_YCBCR_P010");
    CHECK_AND_RETURN_RET_LOG(srcBuffer->GetWidth() < VPE_MAX_IMAGE_SIZE && srcBuffer->GetHeight() < VPE_MAX_IMAGE_SIZE,
        ALGO_ERROR_INVALID_VALUE, "input img size too large");
    return ALGO_SUCCESS;
}

AlgoErrorCode MetadataGenerator::Process(sptr<SurfaceBuffer> &srcBuffer)
{
    auto ret = CheckParameter(srcBuffer);
    if (ret != ALGO_SUCCESS) {
        return ret;
    }
    double maxGray = 0;
    double avgGray = 0;
    CalHist(srcBuffer, &maxGray, &avgGray);
    HdrStaticMetadata staticMetadata;
    staticMetadata.smpte2086.displayPrimaryRed.x = 35400; // 35400 by hdr10
    staticMetadata.smpte2086.displayPrimaryRed.y = 14600; // 14600 by hdr10
    staticMetadata.smpte2086.displayPrimaryGreen.x = 8500; // 8500 by hdr10
    staticMetadata.smpte2086.displayPrimaryGreen.y = 39850; // 39850 by hdr10
    staticMetadata.smpte2086.displayPrimaryBlue.x = 6550; // 6550 by hdr10
    staticMetadata.smpte2086.displayPrimaryBlue.y = 2300; // 2300 by hdr10
    staticMetadata.smpte2086.whitePoint.x = 15635; // 15635 by hdr10
    staticMetadata.smpte2086.whitePoint.y = 16450; // 16450 by hdr10
    staticMetadata.smpte2086.maxLuminance = 10000000; // 10000000 by hdr10
    staticMetadata.smpte2086.minLuminance = 50; // 50 by hdr10
    staticMetadata.cta861.maxContentLightLevel = PQforward(maxGray) * 10000.0; // PQ 10000.0 nit
    staticMetadata.cta861.maxFrameAverageLightLevel = PQforward(avgGray) * 10000.0;
    int metadataLen = sizeof(staticMetadata);
    std::vector<uint8_t> metaData;
    metaData.resize(metadataLen);
    errno_t err = memcpy_s(metaData.data(), metadataLen, &staticMetadata, metadataLen);
    CHECK_AND_RETURN_RET_LOG(EOK == err, ALGO_ERROR_UNKNOWN, "memcpy fail!");
    if (srcBuffer->SetMetadata(ATTRKEY_HDR_STATIC_METADATA, metaData) != GSERROR_OK) {
        VPE_LOGE("input surface setmetadata fail");
        return ALGO_ERROR_PROCESS_FAILED;
    }
    return ALGO_SUCCESS;
}
