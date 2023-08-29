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
#if defined(VIDEO_SUPPORT)

#define HST_LOG_TAG "CodecPort"

#include "codec_port.h"
#include "codec_utils.h"
#include "foundation/log.h"
#include "hdf_base.h"
#include "plugin/common/plugin_buffer.h"

namespace {
    constexpr uint32_t HDI_FRAME_RATE_MOVE = 16; // hdi frame rate need move 16
    constexpr uint32_t HDI_VIDEO_ALIGNMENT = 16;
}
namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
CodecPort::CodecPort(CodecComponentType* component, uint32_t portIndex, const CompVerInfo& verInfo)
    : codecComp_(component), portIndex_(portIndex), verInfo_(verInfo)
{
    InitOmxParam(portDef_, verInfo_);
    portDef_.nPortIndex = portIndex;

/*    InitHdiParam(nativeBufferParams_, verInfo_);
    nativeBufferParams_.portIndex = portIndex;
    MEDIA_LOG_D("TEST-PortIndex: " PUBLIC_LOG_U32, portIndex);

    InitHdiParam(bufferType_, verInfo_);
    bufferType_.portIndex = portIndex;
    MEDIA_LOG_D("TEST-bufferType_-PortIndex: " PUBLIC_LOG_U32, portIndex);*/
}

Status CodecPort::Config(Meta& meta)
{
    MEDIA_LOG_D("Config Start");
    auto ret = HdiGetParameter(codecComp_, OMX_IndexParamPortDefinition, portDef_);
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_PARAMETER, "HdiGetParameter portDef failed");
    std::string mime;
    uint32_t height;
    uint32_t width;
    uint32_t frameRate;
    int64_t bitRate;
    Plugin::VideoPixelFormat vdecFormat;
    FALSE_LOG(meta.Get<Tag::MIME>(mime));
    FALSE_LOG(meta.Get<Tag::VIDEO_PIXEL_FORMAT>(vdecFormat));
    FALSE_LOG(meta.Get<Tag::VIDEO_HEIGHT>(height));
    FALSE_LOG(meta.Get<Tag::VIDEO_WIDTH>(width));
    FALSE_LOG(meta.Get<Tag::VIDEO_FRAME_RATE>(frameRate));
    FALSE_LOG(meta.Get<Tag::MEDIA_BITRATE>(bitRate));
    portDef_.format.video.eCompressionFormat = CodingTypeHstToHdi(mime);
    portDef_.format.video.eColorFormat = FormatHstToOmx(vdecFormat);
    portDef_.format.video.nFrameHeight = AlignUp(height, HDI_VIDEO_ALIGNMENT);
    portDef_.format.video.nSliceHeight = AlignUp(height, HDI_VIDEO_ALIGNMENT);
    portDef_.format.video.nFrameWidth = AlignUp(width, HDI_VIDEO_ALIGNMENT);
    MEDIA_LOG_D("PORT-width: " PUBLIC_LOG_U32 ", height: " PUBLIC_LOG_U32, width, height);
    portDef_.format.video.nStride = static_cast<int32_t>(AlignUp(width, HDI_VIDEO_ALIGNMENT));
    portDef_.format.video.xFramerate = frameRate << HDI_FRAME_RATE_MOVE;
    MEDIA_LOG_D("frame_rate: " PUBLIC_LOG_U32, portDef_.format.video.xFramerate);
    portDef_.format.video.nBitrate = static_cast<uint32_t>(bitRate);

    MEDIA_LOG_W("Before-set-eCompressionFormat: " PUBLIC_LOG_D32, portDef_.format.video.eCompressionFormat);
    MEDIA_LOG_W("Before-set-eColorFormat: " PUBLIC_LOG_D32, portDef_.format.video.eColorFormat);
    MEDIA_LOG_W("Before-set-nFrameHeight: " PUBLIC_LOG_U32, portDef_.format.video.nFrameHeight);
    MEDIA_LOG_W("Before-set-nSliceHeight: " PUBLIC_LOG_U32, portDef_.format.video.nSliceHeight);
    MEDIA_LOG_W("Before-set-nFrameWidth: " PUBLIC_LOG_U32, portDef_.format.video.nFrameWidth);
    MEDIA_LOG_W("Before-set-nStride: " PUBLIC_LOG_U32, portDef_.format.video.nStride);
    MEDIA_LOG_W("Before-set-xFramerate: " PUBLIC_LOG_U32, portDef_.format.video.xFramerate);
    MEDIA_LOG_W("Before-set-nBitrate: " PUBLIC_LOG_U32, portDef_.format.video.nBitrate);
    (void) nativeBufferParams_;
    ret = HdiSetParameter(codecComp_, OMX_IndexParamPortDefinition, portDef_);
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_PARAMETER, "HdiSetParameter failed");

/*    ConfigPortDefine(width, height, static_cast<int32_t>(AlignUp(width, HDI_VIDEO_ALIGNMENT)), FormatHstToOmx(vdecFormat));
    ConfigPortFormatType(frameRate, CodingTypeHstToHdi(mime));
    CheckAndUseBufferHandle();
    SetFrameRate(frameRate);

    MEDIA_LOG_D("RK NOT Set port config param nativeBufferParams_");
    if (nativeBufferParams_.portIndex == 1) {
        MEDIA_LOG_D("TEST-nativeBufferParams_");
        nativeBufferParams_.enable = OMX_TRUE;
        ret = HdiSetParameter(codecComp_, OMX_IndexCodecExtEnableNativeBuffer, nativeBufferParams_);
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_PARAMETER,
                           "HdiSetNativeBufferParams fail, portIndex: " PUBLIC_LOG_U32, nativeBufferParams_.portIndex);
    }*/
    return Status::OK;
}

int32_t CodecPort::ConfigPortDefine(uint32_t width, uint32_t height, uint32_t nStride, OMX_COLOR_FORMATTYPE formatType)
{
    OMX_PARAM_PORTDEFINITIONTYPE param;
    InitOmxParam(param, verInfo_);
    param.nPortIndex = portIndex_;
    auto ret = HdiGetParameter(codecComp_, OMX_IndexParamPortDefinition, param);
    FALSE_LOG(ret == HDF_SUCCESS);
    MEDIA_LOG_W("PortIndex: " PUBLIC_LOG_U32 ", eCompressionFormat: " PUBLIC_LOG_D32 ", eColorFormat: " PUBLIC_LOG_D32,
                portIndex_, param.format.video.eCompressionFormat, param.format.video.eColorFormat);
    setParmValue(param, width, height, nStride);

    if (portIndex_ == 0) { // inPort
        // set width and height on input port
        ret = HdiSetParameter(codecComp_, OMX_IndexParamPortDefinition, param);
        FALSE_LOG(ret == HDF_SUCCESS);
        return 0;
    }
    // set width, height and color format on output port
    param.format.video.eColorFormat = formatType;  // YUV420SP
    ret = HdiSetParameter(codecComp_, OMX_IndexParamPortDefinition, param);
    FALSE_LOG(ret == HDF_SUCCESS);
    return 0;
}

void CodecPort::setParmValue(OMX_PARAM_PORTDEFINITIONTYPE &param, uint32_t width, uint32_t height, uint32_t stride)
{
    param.format.video.nFrameWidth = width;
    param.format.video.nFrameHeight = height;
    param.format.video.nStride = stride;
    param.format.video.nSliceHeight = height;
}

void CodecPort::ConfigPortFormatType(uint32_t frameRate, OMX_VIDEO_CODINGTYPE codingType)
{
    OMX_VIDEO_PARAM_PORTFORMATTYPE param;
    InitOmxParam(param, verInfo_);
    param.nPortIndex = portIndex_;

    // PORT_INDEX_INPUT
    if (param.nPortIndex == 0) {
        auto ret = HdiGetParameter(codecComp_, OMX_IndexParamVideoPortFormat, param);
        FALSE_LOG(ret == HDF_SUCCESS);
        MEDIA_LOG_W("set Format PortIndex: " PUBLIC_LOG_U32 ", eCompressionFormat: " PUBLIC_LOG_D32 ", eColorFormat: " PUBLIC_LOG_D32,
                    portIndex_, param.eCompressionFormat, param.eColorFormat);
        param.xFramerate = frameRate << HDI_FRAME_RATE_MOVE;  // 30fps,Q16 format
        param.eCompressionFormat = codingType;
        ret = HdiSetParameter(codecComp_, OMX_IndexParamVideoPortFormat, param);
        FALSE_LOG(ret == HDF_SUCCESS);
    }
}

void CodecPort::CheckAndUseBufferHandle()
{
    if (bufferType_.portIndex == 1) {
        SupportBufferType supportBufferTypes;
        InitHdiParam(supportBufferTypes, verInfo_);
        supportBufferTypes.portIndex = portIndex_;
        auto err = HdiGetParameter(codecComp_, OMX_IndexParamSupportBufferType, supportBufferTypes);
        FALSE_LOG(err == HDF_SUCCESS);
        if (!(supportBufferTypes.bufferTypes & CODEC_BUFFER_TYPE_HANDLE)) {
            MEDIA_LOG_E("No CODEC_BUFFER_TYPE_HANDLE, support bufferType: " PUBLIC_LOG_U32, supportBufferTypes.bufferTypes);
        }

        bufferType_.bufferType = CODEC_BUFFER_TYPE_HANDLE;
        auto ret = HdiSetParameter(codecComp_, OMX_IndexParamUseBufferType, bufferType_);
        FALSE_LOG(ret == HDF_SUCCESS);
    }
}

void CodecPort::SetFrameRate(uint32_t frameRate)
{
    OMX_PARAM_U32TYPE param;
    InitOmxParam(param, verInfo_);
    param.nPortIndex = portIndex_;
    param.nU32 = frameRate << HDI_FRAME_RATE_MOVE;
    auto ret = HdiSetParameter(codecComp_, OMX_IndexCodecExtConfigOperatingRate, param);
    FALSE_LOG(ret == HDF_SUCCESS);
}

Status CodecPort::QueryParam(HdiPortParam& portInfo)
{
    MEDIA_LOG_D("QueryParam Start");
    auto ret = HdiGetParameter(codecComp_, OMX_IndexParamPortDefinition, portDef_);
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_INVALID_PARAMETER, "HdiGetParameter failed");
    portInfo.bufferCount = portDef_.nBufferCountActual;
    portInfo.bufferSize = portDef_.nBufferSize;
/*    portInfo.width = portDef_.format.video.nFrameWidth;
    portInfo.height = portDef_.format.video.nFrameHeight;*/
    portInfo.enabled = portDef_.bEnabled;
    return Status::OK;
}
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif