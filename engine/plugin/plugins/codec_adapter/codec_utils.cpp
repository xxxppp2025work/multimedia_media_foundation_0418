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

#define HST_LOG_TAG "CodecUtils"

#include "codec_utils.h"
#include <map>
#include "codec_omx_ext.h"
#include "display_type.h"
#include "foundation/log.h"
#include "hdf_base.h"
#include "OMX_Core.h"
#include "OMX_IndexExt.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
const static std::map<HDF_STATUS, std::string> hdfStatusMap = {
    {HDF_STATUS::HDF_SUCCESS, "HDF_SUCCESS"},
    {HDF_STATUS::HDF_FAILURE, "HDF_FAILURE"},
    {HDF_STATUS::HDF_ERR_NOT_SUPPORT, "HDF_ERR_NOT_SUPPORT"},
    {HDF_STATUS::HDF_ERR_INVALID_PARAM, "HDF_ERR_INVALID_PARAM"},
    {HDF_STATUS::HDF_ERR_INVALID_OBJECT, "HDF_ERR_INVALID_OBJECT"},
    {HDF_STATUS::HDF_ERR_MALLOC_FAIL, "HDF_ERR_MALLOC_FAIL"},
    {HDF_STATUS::HDF_ERR_TIMEOUT, "HDF_ERR_TIMEOUT"},
    {HDF_STATUS::HDF_ERR_THREAD_CREATE_FAIL, "HDF_ERR_THREAD_CREATE_FAIL"},
    {HDF_STATUS::HDF_ERR_QUEUE_FULL, "HDF_ERR_QUEUE_FULL"},
    {HDF_STATUS::HDF_ERR_DEVICE_BUSY, "HDF_ERR_DEVICE_BUSY"},
    {HDF_STATUS::HDF_ERR_IO, "HDF_ERR_IO"},
    {HDF_STATUS::HDF_ERR_BAD_FD, "HDF_ERR_BAD_FD"},
    {HDF_STATUS::HDF_ERR_NOPERM, "HDF_ERR_NOPERM"},
    {HDF_STATUS::HDF_BSP_ERR_OP, "HDF_BSP_ERR_OP"},
    {HDF_STATUS::HDF_ERR_BSP_PLT_API_ERR, "HDF_ERR_BSP_PLT_API_ERR"},
    {HDF_STATUS::HDF_PAL_ERR_DEV_CREATE, "HDF_PAL_ERR_DEV_CREATE"},
    {HDF_STATUS::HDF_PAL_ERR_INNER, "HDF_PAL_ERR_INNER"},
    {HDF_STATUS::HDF_DEV_ERR_NO_MEMORY, "HDF_DEV_ERR_NO_MEMORY"},
    {HDF_STATUS::HDF_DEV_ERR_NO_DEVICE, "HDF_DEV_ERR_NO_DEVICE"},
    {HDF_STATUS::HDF_DEV_ERR_NO_DEVICE_SERVICE, "HDF_DEV_ERR_NO_DEVICE_SERVICE"},
    {HDF_STATUS::HDF_DEV_ERR_DEV_INIT_FAIL, "HDF_DEV_ERR_DEV_INIT_FAIL"},
    {HDF_STATUS::HDF_DEV_ERR_PUBLISH_FAIL, "HDF_DEV_ERR_PUBLISH_FAIL"},
    {HDF_STATUS::HDF_DEV_ERR_ATTACHDEV_FAIL, "HDF_DEV_ERR_ATTACHDEV_FAIL"},
    {HDF_STATUS::HDF_DEV_ERR_NODATA, "HDF_DEV_ERR_NODATA"},
    {HDF_STATUS::HDF_DEV_ERR_NORANGE, "HDF_DEV_ERR_NORANGE"},
    {HDF_STATUS::HDF_DEV_ERR_OP, "HDF_DEV_ERR_OP"},
};

const static std::map<OMX_ERRORTYPE, std::string> omxErrorTypeMap = {
    {OMX_ErrorNone, "OMX_ErrorNone"},
    {OMX_ErrorInsufficientResources, "OMX_ErrorInsufficientResources"},
    {OMX_ErrorUndefined, "OMX_ErrorUndefined"},
    {OMX_ErrorInvalidComponentName, "OMX_ErrorInvalidComponentName"},
    {OMX_ErrorComponentNotFound, "OMX_ErrorComponentNotFound"},
    {OMX_ErrorInvalidComponent, "OMX_ErrorInvalidComponent"},
    {OMX_ErrorBadParameter, "OMX_ErrorBadParameter"},
    {OMX_ErrorNotImplemented, "OMX_ErrorNotImplemented"},
    {OMX_ErrorUnderflow, "OMX_ErrorUnderflow"},
    {OMX_ErrorOverflow, "OMX_ErrorOverflow"},
    {OMX_ErrorHardware, "OMX_ErrorHardware"},
    {OMX_ErrorInvalidState, "OMX_ErrorInvalidState"},
    {OMX_ErrorStreamCorrupt, "OMX_ErrorStreamCorrupt"},
    {OMX_ErrorPortsNotCompatible, "OMX_ErrorPortsNotCompatible"},
    {OMX_ErrorResourcesLost, "OMX_ErrorResourcesLost"},
    {OMX_ErrorNoMore, "OMX_ErrorNoMore"},
    {OMX_ErrorVersionMismatch, "OMX_ErrorVersionMismatch"},
    {OMX_ErrorNotReady, "OMX_ErrorNotReady"},
    {OMX_ErrorTimeout, "OMX_ErrorTimeout"},
    {OMX_ErrorSameState, "OMX_ErrorSameState"},
    {OMX_ErrorResourcesPreempted, "OMX_ErrorResourcesPreempted"},
    {OMX_ErrorPortUnresponsiveDuringAllocation, "OMX_ErrorPortUnresponsiveDuringAllocation"},
    {OMX_ErrorPortUnresponsiveDuringDeallocation, "OMX_ErrorPortUnresponsiveDuringDeallocation"},
    {OMX_ErrorPortUnresponsiveDuringStop, "OMX_ErrorPortUnresponsiveDuringStop"},
    {OMX_ErrorIncorrectStateTransition, "OMX_ErrorIncorrectStateTransition"},
    {OMX_ErrorIncorrectStateOperation, "OMX_ErrorIncorrectStateOperation"},
    {OMX_ErrorUnsupportedSetting, "OMX_ErrorUnsupportedSetting"},
    {OMX_ErrorUnsupportedIndex, "OMX_ErrorUnsupportedIndex"},
    {OMX_ErrorBadPortIndex, "OMX_ErrorBadPortIndex"},
    {OMX_ErrorPortUnpopulated, "OMX_ErrorPortUnpopulated"},
    {OMX_ErrorComponentSuspended, "OMX_ErrorComponentSuspended"},
    {OMX_ErrorDynamicResourcesUnavailable, "OMX_ErrorDynamicResourcesUnavailable"},
    {OMX_ErrorMbErrorsInFrame, "OMX_ErrorMbErrorsInFrame"},
    {OMX_ErrorFormatNotDetected, "OMX_ErrorFormatNotDetected"},
    {OMX_ErrorContentPipeOpenFailed, "OMX_ErrorContentPipeOpenFailed"},
    {OMX_ErrorContentPipeCreationFailed, "OMX_ErrorContentPipeCreationFailed"},
    {OMX_ErrorSeperateTablesUsed, "OMX_ErrorSeperateTablesUsed"},
    {OMX_ErrorTunnelingUnsupported, "OMX_ErrorTunnelingUnsupported"},
    {OMX_ErrorKhronosExtensions, "OMX_ErrorKhronosExtensions"},
    {OMX_ErrorVendorStartUnused, "OMX_ErrorVendorStartUnused"},
    {OMX_ErrorMax, "OMX_ErrorMax"},
};

const static std::pair<int32_t, Status> retStatusMap[] = {
    {HDF_SUCCESS, Status::OK},
    {HDF_FAILURE, Status::ERROR_UNKNOWN},
    {HDF_ERR_NOT_SUPPORT, Status::ERROR_INVALID_OPERATION},
    {HDF_ERR_INVALID_PARAM, Status::ERROR_INVALID_PARAMETER},
    {HDF_ERR_MALLOC_FAIL, Status::ERROR_NO_MEMORY},
};

std::string HdfStatus2String(int32_t status)
{
    auto it = hdfStatusMap.find(static_cast<HDF_STATUS>(status));
    if (it != hdfStatusMap.end()) {
        return it->second;
    }
    MEDIA_LOG_E("Not find value: " PUBLIC_LOG_D32 " in hdfStatusMap", status);
    return "null";
}

std::string OmxErrorType2String(uint32_t errorType)
{
    auto it = omxErrorTypeMap.find(static_cast<OMX_ERRORTYPE>(errorType));
    if (it != omxErrorTypeMap.end()) {
        return it->second;
    }
    MEDIA_LOG_E("Not find value: " PUBLIC_LOG_U32 " in omxErrorTypeMap", errorType);
    return "null";
}

template<typename T, typename U>
bool TranslatesByMap(const T& t, U& u, const std::pair<T, U>* transMap, size_t mapSize)
{
    for (size_t cnt = 0; cnt < mapSize; cnt++) {
        if (t == transMap[cnt].first) {
            u = transMap[cnt].second;
            return true;
        }
    }
    return false;
}

Status TransHdiRetVal2Status(const int32_t& ret)
{
    Status status = Status::ERROR_UNKNOWN;
    TranslatesByMap(ret, status, retStatusMap, sizeof(retStatusMap) / sizeof(retStatusMap[0]));
    return status;
}

uint32_t Translate2omxFlagSet(uint64_t pluginFlags)
{
    uint32_t ret = 0;
    if (pluginFlags == BUFFER_FLAG_EOS) {
        ret = OMX_BUFFERFLAG_EOS;
    }
    return ret;
}

uint64_t Translate2PluginFlagSet(uint32_t omxBufFlag)
{
    uint64_t ret = 0;
    if (omxBufFlag == OMX_BUFFERFLAG_EOS) {
        ret = BUFFER_FLAG_EOS;
    }
    return ret;
}

static const std::map<std::string, OMX_VIDEO_CODINGTYPE> compressHstOmx = {
    {MEDIA_MIME_VIDEO_H264, OMX_VIDEO_CodingAVC},
    {MEDIA_MIME_VIDEO_H265, static_cast<OMX_VIDEO_CODINGTYPE>(CODEC_OMX_VIDEO_CodingHEVC)}
};

OMX_VIDEO_CODINGTYPE CodingTypeHstToHdi(const std::string& format)
{
    if (compressHstOmx.find(format) != compressHstOmx.end()) {
        return compressHstOmx.at(format);
    }
    return OMX_VIDEO_CodingUnused;
}

static const std::map<VideoPixelFormat, OMX_COLOR_FORMATTYPE> formatHstOmx = {
    {VideoPixelFormat::NV12, OMX_COLOR_FormatYUV420SemiPlanar},
    {VideoPixelFormat::NV21, OMX_COLOR_FormatYUV420SemiPlanar},
    {VideoPixelFormat::BGRA, OMX_COLOR_Format32bitBGRA8888},
    {VideoPixelFormat::RGBA, OMX_COLOR_Format32bitARGB8888},
    {VideoPixelFormat::YUV420P, OMX_COLOR_FormatYUV420Planar},
};

OMX_COLOR_FORMATTYPE FormatHstToOmx(const VideoPixelFormat format)
{
    if (formatHstOmx.find(format) != formatHstOmx.end()) {
        return formatHstOmx.at(format);
    }
    MEDIA_LOG_W("Unknow VideoPixelFormat: " PUBLIC_LOG_U32, static_cast<uint32_t>(format));
    return OMX_COLOR_FormatUnused;
}

static const std::map<OMX_STATETYPE, std::string> omxStateMap = {
    {OMX_StateInvalid, "OMX_StateInvalid"},
    {OMX_StateLoaded, "OMX_StateLoaded"},
    {OMX_StateLoaded, "OMX_StateLoaded"},
    {OMX_StateIdle, "OMX_StateIdle"},
    {OMX_StateExecuting, "OMX_StateExecuting"},
    {OMX_StatePause, "OMX_StatePause"},
    {OMX_StateWaitForResources, "OMX_StateWaitForResources"},
    {OMX_StateKhronosExtensions, "OMX_StateKhronosExtensions"},
    {OMX_StateVendorStartUnused, "OMX_StateVendorStartUnused"},
    {OMX_StateMax, "OMX_StateMax"},
};

std::string OmxStateToString(OMX_STATETYPE state)
{
    auto iter = omxStateMap.find(state);
    if (iter != omxStateMap.end()) {
        return iter->second;
    }
    MEDIA_LOG_W("Not find value, maybe update the map");
    return "null";
}

uint32_t GetOmxBufferType(const MemoryType& bufMemType, bool isInput)
{
    uint32_t bufferType;
    switch (bufMemType) {
        case MemoryType::SHARE_MEMORY:
            bufferType = CODEC_BUFFER_TYPE_AVSHARE_MEM_FD;
            break;
        case MemoryType::SURFACE_BUFFER:
            bufferType = CODEC_BUFFER_TYPE_HANDLE;
            if (isInput) {
                bufferType = CODEC_BUFFER_TYPE_DYNAMIC_HANDLE;
            }
            break;
        default:
            bufferType = CODEC_BUFFER_TYPE_INVALID;
            MEDIA_LOG_E("MemoryType Error");
    }
    return bufferType;
}

static const std::map<OMX_INDEXTYPE, std::string> omxIndexTypeMap = {
    {OMX_IndexComponentStartUnused, "OMX_IndexComponentStartUnused"},
    {OMX_IndexParamPriorityMgmt, "OMX_IndexParamPriorityMgmt"},
    {OMX_IndexParamAudioInit, "OMX_IndexParamAudioInit"},
    {OMX_IndexParamImageInit, "OMX_IndexParamImageInit"},
    {OMX_IndexParamVideoInit, "OMX_IndexParamVideoInit"},
    {OMX_IndexParamOtherInit, "OMX_IndexParamOtherInit"},
    {OMX_IndexParamNumAvailableStreams, "OMX_IndexParamNumAvailableStreams"},
    {OMX_IndexParamActiveStream, "OMX_IndexParamActiveStream"},
    {OMX_IndexParamSuspensionPolicy, "OMX_IndexParamSuspensionPolicy"},
    {OMX_IndexParamComponentSuspended, "OMX_IndexParamComponentSuspended"},
    {OMX_IndexConfigCapturing, "OMX_IndexConfigCapturing"},
    {OMX_IndexConfigCaptureMode, "OMX_IndexConfigCaptureMode"},
    {OMX_IndexAutoPauseAfterCapture, "OMX_IndexAutoPauseAfterCapture"},
    {OMX_IndexParamContentURI, "OMX_IndexParamContentURI"},
    {OMX_IndexParamCustomContentPipe, "OMX_IndexParamCustomContentPipe"},
    {OMX_IndexParamDisableResourceConcealment, "OMX_IndexParamDisableResourceConcealment"},
    {OMX_IndexConfigMetadataItemCount, "OMX_IndexConfigMetadataItemCount"},
    {OMX_IndexConfigContainerNodeCount, "OMX_IndexConfigContainerNodeCount"},
    {OMX_IndexConfigMetadataItem, "OMX_IndexConfigMetadataItem"},
    {OMX_IndexConfigCounterNodeID, "OMX_IndexConfigCounterNodeID"},
    {OMX_IndexParamMetadataFilterType, "OMX_IndexParamMetadataFilterType"},
    {OMX_IndexParamMetadataKeyFilter, "OMX_IndexParamMetadataKeyFilter"},
    {OMX_IndexConfigPriorityMgmt, "OMX_IndexConfigPriorityMgmt"},
    {OMX_IndexParamStandardComponentRole, "OMX_IndexParamStandardComponentRole"},
    {OMX_IndexPortStartUnused, "OMX_IndexPortStartUnused"},
    {OMX_IndexParamPortDefinition, "OMX_IndexParamPortDefinition"},
    {OMX_IndexParamCompBufferSupplier, "OMX_IndexParamCompBufferSupplier"},
    {OMX_IndexReservedStartUnused, "OMX_IndexReservedStartUnused"},
    {OMX_IndexAudioStartUnused, "OMX_IndexAudioStartUnused"},
    {OMX_IndexParamAudioPortFormat, "OMX_IndexParamAudioPortFormat"},
    {OMX_IndexParamAudioPcm, "OMX_IndexParamAudioPcm"},
    {OMX_IndexParamAudioAac, "OMX_IndexParamAudioAac"},
    {OMX_IndexParamAudioRa, "OMX_IndexParamAudioRa"},
    {OMX_IndexParamAudioMp3, "OMX_IndexParamAudioMp3"},
    {OMX_IndexParamAudioAdpcm, "OMX_IndexParamAudioAdpcm"},
    {OMX_IndexParamAudioG723, "OMX_IndexParamAudioG723"},
    {OMX_IndexParamAudioG729, "OMX_IndexParamAudioG729"},
    {OMX_IndexParamAudioAmr, "OMX_IndexParamAudioAmr"},
    {OMX_IndexParamAudioWma, "OMX_IndexParamAudioWma"},
    {OMX_IndexParamAudioSbc, "OMX_IndexParamAudioSbc"},
    {OMX_IndexParamAudioMidi, "OMX_IndexParamAudioMidi"},
    {OMX_IndexParamAudioGsm_FR, "OMX_IndexParamAudioGsm_FR"},
    {OMX_IndexParamAudioMidiLoadUserSound, "OMX_IndexParamAudioMidiLoadUserSound"},
    {OMX_IndexParamAudioG726, "OMX_IndexParamAudioG726"},
    {OMX_IndexParamAudioGsm_EFR, "OMX_IndexParamAudioGsm_EFR"},
    {OMX_IndexParamAudioGsm_HR, "OMX_IndexParamAudioGsm_HR"},
    {OMX_IndexParamAudioPdc_FR, "OMX_IndexParamAudioPdc_FR"},
    {OMX_IndexParamAudioPdc_EFR, "OMX_IndexParamAudioPdc_EFR"},
    {OMX_IndexParamAudioPdc_HR, "OMX_IndexParamAudioPdc_HR"},
    {OMX_IndexParamAudioTdma_FR, "OMX_IndexParamAudioTdma_FR"},
    {OMX_IndexParamAudioTdma_EFR, "OMX_IndexParamAudioTdma_EFR"},
    {OMX_IndexParamAudioQcelp8, "OMX_IndexParamAudioQcelp8"},
    {OMX_IndexParamAudioQcelp13, "OMX_IndexParamAudioQcelp13"},
    {OMX_IndexParamAudioEvrc, "OMX_IndexParamAudioEvrc"},
    {OMX_IndexParamAudioSmv, "OMX_IndexParamAudioSmv"},
    {OMX_IndexParamAudioVorbis, "OMX_IndexParamAudioVorbis"},
    {OMX_IndexConfigAudioMidiImmediateEvent, "OMX_IndexConfigAudioMidiImmediateEvent"},
    {OMX_IndexConfigAudioMidiControl, "OMX_IndexConfigAudioMidiControl"},
    {OMX_IndexConfigAudioMidiSoundBankProgram, "OMX_IndexConfigAudioMidiSoundBankProgram"},
    {OMX_IndexConfigAudioMidiStatus, "OMX_IndexConfigAudioMidiStatus"},
    {OMX_IndexConfigAudioMidiMetaEvent, "OMX_IndexConfigAudioMidiMetaEvent"},
    {OMX_IndexConfigAudioMidiMetaEventData, "OMX_IndexConfigAudioMidiMetaEventData"},
    {OMX_IndexConfigAudioVolume, "OMX_IndexConfigAudioVolume"},
    {OMX_IndexConfigAudioBalance, "OMX_IndexConfigAudioBalance"},
    {OMX_IndexConfigAudioChannelMute, "OMX_IndexConfigAudioChannelMute"},
    {OMX_IndexConfigAudioMute, "OMX_IndexConfigAudioMute"},
    {OMX_IndexConfigAudioLoudness, "OMX_IndexConfigAudioLoudness"},
    {OMX_IndexConfigAudioEchoCancelation, "OMX_IndexConfigAudioEchoCancelation"},
    {OMX_IndexConfigAudioNoiseReduction, "OMX_IndexConfigAudioNoiseReduction"},
    {OMX_IndexConfigAudioBass, "OMX_IndexConfigAudioBass"},
    {OMX_IndexConfigAudioTreble, "OMX_IndexConfigAudioTreble"},
    {OMX_IndexConfigAudioStereoWidening, "OMX_IndexConfigAudioStereoWidening"},
    {OMX_IndexConfigAudioChorus, "OMX_IndexConfigAudioChorus"},
    {OMX_IndexConfigAudioEqualizer, "OMX_IndexConfigAudioEqualizer"},
    {OMX_IndexConfigAudioReverberation, "OMX_IndexConfigAudioReverberation"},
    {OMX_IndexConfigAudioChannelVolume, "OMX_IndexConfigAudioChannelVolume"},
    {OMX_IndexImageStartUnused, "OMX_IndexImageStartUnused"},
    {OMX_IndexParamImagePortFormat, "OMX_IndexParamImagePortFormat"},
    {OMX_IndexParamFlashControl, "OMX_IndexParamFlashControl"},
    {OMX_IndexConfigFocusControl, "OMX_IndexConfigFocusControl"},
    {OMX_IndexParamQFactor, "OMX_IndexParamQFactor"},
    {OMX_IndexParamQuantizationTable, "OMX_IndexParamQuantizationTable"},
    {OMX_IndexParamHuffmanTable, "OMX_IndexParamHuffmanTable"},
    {OMX_IndexConfigFlashControl, "OMX_IndexConfigFlashControl"},
    {OMX_IndexVideoStartUnused, "OMX_IndexVideoStartUnused"},
    {OMX_IndexParamVideoPortFormat, "OMX_IndexParamVideoPortFormat"},
    {OMX_IndexParamVideoQuantization, "OMX_IndexParamVideoQuantization"},
    {OMX_IndexParamVideoFastUpdate, "OMX_IndexParamVideoFastUpdate"},
    {OMX_IndexParamVideoBitrate, "OMX_IndexParamVideoBitrate"},
    {OMX_IndexParamVideoMotionVector, "OMX_IndexParamVideoMotionVector"},
    {OMX_IndexParamVideoIntraRefresh, "OMX_IndexParamVideoIntraRefresh"},
    {OMX_IndexParamVideoErrorCorrection, "OMX_IndexParamVideoErrorCorrection"},
    {OMX_IndexParamVideoVBSMC, "OMX_IndexParamVideoVBSMC"},
    {OMX_IndexParamVideoMpeg2, "OMX_IndexParamVideoMpeg2"},
    {OMX_IndexParamVideoMpeg4, "OMX_IndexParamVideoMpeg4"},
    {OMX_IndexParamVideoWmv, "OMX_IndexParamVideoWmv"},
    {OMX_IndexParamVideoRv, "OMX_IndexParamVideoRv"},
    {OMX_IndexParamVideoAvc, "OMX_IndexParamVideoAvc"},
    {OMX_IndexParamVideoH263, "OMX_IndexParamVideoH263"},
    {OMX_IndexParamVideoProfileLevelQuerySupported, "OMX_IndexParamVideoProfileLevelQuerySupported"},
    {OMX_IndexParamVideoProfileLevelCurrent, "OMX_IndexParamVideoProfileLevelCurrent"},
    {OMX_IndexConfigVideoBitrate, "OMX_IndexConfigVideoBitrate"},
    {OMX_IndexConfigVideoFramerate, "OMX_IndexConfigVideoFramerate"},
    {OMX_IndexConfigVideoIntraVOPRefresh, "OMX_IndexConfigVideoIntraVOPRefresh"},
    {OMX_IndexConfigVideoIntraMBRefresh, "OMX_IndexConfigVideoIntraMBRefresh"},
    {OMX_IndexConfigVideoMBErrorReporting, "OMX_IndexConfigVideoMBErrorReporting"},
    {OMX_IndexParamVideoMacroblocksPerFrame, "OMX_IndexParamVideoMacroblocksPerFrame"},
    {OMX_IndexConfigVideoMacroBlockErrorMap, "OMX_IndexConfigVideoMacroBlockErrorMap"},
    {OMX_IndexParamVideoSliceFMO, "OMX_IndexParamVideoSliceFMO"},
    {OMX_IndexConfigVideoAVCIntraPeriod, "OMX_IndexConfigVideoAVCIntraPeriod"},
    {OMX_IndexConfigVideoNalSize, "OMX_IndexConfigVideoNalSize"},
    {OMX_IndexCommonStartUnused, "OMX_IndexCommonStartUnused"},
    {OMX_IndexParamCommonDeblocking, "OMX_IndexParamCommonDeblocking"},
    {OMX_IndexParamCommonSensorMode, "OMX_IndexParamCommonSensorMode"},
    {OMX_IndexParamCommonInterleave, "OMX_IndexParamCommonInterleave"},
    {OMX_IndexConfigCommonColorFormatConversion, "OMX_IndexConfigCommonColorFormatConversion"},
    {OMX_IndexConfigCommonScale, "OMX_IndexConfigCommonScale"},
    {OMX_IndexConfigCommonImageFilter, "OMX_IndexConfigCommonImageFilter"},
    {OMX_IndexConfigCommonColorEnhancement, "OMX_IndexConfigCommonColorEnhancement"},
    {OMX_IndexConfigCommonColorKey, "OMX_IndexConfigCommonColorKey"},
    {OMX_IndexConfigCommonColorBlend, "OMX_IndexConfigCommonColorBlend"},
    {OMX_IndexConfigCommonFrameStabilisation, "OMX_IndexConfigCommonFrameStabilisation"},
    {OMX_IndexConfigCommonRotate, "OMX_IndexConfigCommonRotate"},
    {OMX_IndexConfigCommonMirror, "OMX_IndexConfigCommonMirror"},
    {OMX_IndexConfigCommonOutputPosition, "OMX_IndexConfigCommonOutputPosition"},
    {OMX_IndexConfigCommonInputCrop, "OMX_IndexConfigCommonInputCrop"},
    {OMX_IndexConfigCommonOutputCrop, "OMX_IndexConfigCommonOutputCrop"},
    {OMX_IndexConfigCommonDigitalZoom, "OMX_IndexConfigCommonDigitalZoom"},
    {OMX_IndexConfigCommonOpticalZoom, "OMX_IndexConfigCommonOpticalZoom"},
    {OMX_IndexConfigCommonWhiteBalance, "OMX_IndexConfigCommonWhiteBalance"},
    {OMX_IndexConfigCommonExposure, "OMX_IndexConfigCommonExposure"},
    {OMX_IndexConfigCommonContrast, "OMX_IndexConfigCommonContrast"},
    {OMX_IndexConfigCommonBrightness, "OMX_IndexConfigCommonBrightness"},
    {OMX_IndexConfigCommonBacklight, "OMX_IndexConfigCommonBacklight"},
    {OMX_IndexConfigCommonGamma, "OMX_IndexConfigCommonGamma"},
    {OMX_IndexConfigCommonSaturation, "OMX_IndexConfigCommonSaturation"},
    {OMX_IndexConfigCommonLightness, "OMX_IndexConfigCommonLightness"},
    {OMX_IndexConfigCommonExclusionRect, "OMX_IndexConfigCommonExclusionRect"},
    {OMX_IndexConfigCommonDithering, "OMX_IndexConfigCommonDithering"},
    {OMX_IndexConfigCommonPlaneBlend, "OMX_IndexConfigCommonPlaneBlend"},
    {OMX_IndexConfigCommonExposureValue, "OMX_IndexConfigCommonExposureValue"},
    {OMX_IndexConfigCommonOutputSize, "OMX_IndexConfigCommonOutputSize"},
    {OMX_IndexParamCommonExtraQuantData, "OMX_IndexParamCommonExtraQuantData"},
    {OMX_IndexConfigCommonFocusRegion, "OMX_IndexConfigCommonFocusRegion"},
    {OMX_IndexConfigCommonFocusStatus, "OMX_IndexConfigCommonFocusStatus"},
    {OMX_IndexConfigCommonTransitionEffect, "OMX_IndexConfigCommonTransitionEffect"},
    {OMX_IndexOtherStartUnused, "OMX_IndexOtherStartUnused"},
    {OMX_IndexParamOtherPortFormat, "OMX_IndexParamOtherPortFormat"},
    {OMX_IndexConfigOtherPower, "OMX_IndexConfigOtherPower"},
    {OMX_IndexConfigOtherStats, "OMX_IndexConfigOtherStats"},
    {OMX_IndexTimeStartUnused, "OMX_IndexTimeStartUnused"},
    {OMX_IndexConfigTimeScale, "OMX_IndexConfigTimeScale"},
    {OMX_IndexConfigTimeClockState, "OMX_IndexConfigTimeClockState"},
    {OMX_IndexConfigTimeActiveRefClock, "OMX_IndexConfigTimeActiveRefClock"},
    {OMX_IndexConfigTimeCurrentMediaTime, "OMX_IndexConfigTimeCurrentMediaTime"},
    {OMX_IndexConfigTimeCurrentWallTime, "OMX_IndexConfigTimeCurrentWallTime"},
    {OMX_IndexConfigTimeCurrentAudioReference, "OMX_IndexConfigTimeCurrentAudioReference"},
    {OMX_IndexConfigTimeCurrentVideoReference, "OMX_IndexConfigTimeCurrentVideoReference"},
    {OMX_IndexConfigTimeMediaTimeRequest, "OMX_IndexConfigTimeMediaTimeRequest"},
    {OMX_IndexConfigTimeClientStartTime, "OMX_IndexConfigTimeClientStartTime"},
    {OMX_IndexConfigTimePosition, "OMX_IndexConfigTimePosition"},
    {OMX_IndexConfigTimeSeekMode, "OMX_IndexConfigTimeSeekMode"},
    {OMX_IndexKhronosExtensions, "OMX_IndexKhronosExtensions"},
    {OMX_IndexVendorStartUnused, "OMX_IndexVendorStartUnused"},
    {OMX_IndexMax, "OMX_IndexMax"},
};

static const std::map<OMX_INDEXEXTTYPE, std::string> omxIndexExtMap = {
    {OMX_IndexExtComponentStartUnused, "OMX_IndexExtComponentStartUnused"},
    {OMX_IndexConfigCallbackRequest, "OMX_IndexConfigCallbackRequest"},
    {OMX_IndexConfigCommitMode, "OMX_IndexConfigCommitMode"},
    {OMX_IndexConfigCommit, "OMX_IndexConfigCommit"},
    {OMX_IndexExtPortStartUnused, "OMX_IndexExtPortStartUnused"},
    {OMX_IndexExtAudioStartUnused, "OMX_IndexExtAudioStartUnused"},
    {OMX_IndexExtImageStartUnused, "OMX_IndexExtImageStartUnused"},
    {OMX_IndexExtVideoStartUnused, "OMX_IndexExtVideoStartUnused"},
    {OMX_IndexParamNalStreamFormatSupported, "OMX_IndexParamNalStreamFormatSupported"},
    {OMX_IndexParamNalStreamFormat, "OMX_IndexParamNalStreamFormat"},
    {OMX_IndexParamNalStreamFormatSelect, "OMX_IndexParamNalStreamFormatSelect"},
    {OMX_IndexParamVideoVp8, "OMX_IndexParamVideoVp8"},
    {OMX_IndexConfigVideoVp8ReferenceFrame, "OMX_IndexConfigVideoVp8ReferenceFrame"},
    {OMX_IndexConfigVideoVp8ReferenceFrameType, "OMX_IndexConfigVideoVp8ReferenceFrameType"},
    {OMX_IndexExtCommonStartUnused, "OMX_IndexExtCommonStartUnused"},
    {OMX_IndexExtOtherStartUnused, "OMX_IndexExtOtherStartUnused"},
    {OMX_IndexExtTimeStartUnused, "OMX_IndexExtTimeStartUnused"},
    {OMX_IndexExtMax, "OMX_IndexExtMax"},
};

static const std::map<OmxIndexCodecExType, std::string> omxCodecExtMap = {
    {OMX_IndexExtBufferTypeStartUnused, "OMX_IndexExtBufferTypeStartUnused"},
    {OMX_IndexParamSupportBufferType, "OMX_IndexParamSupportBufferType"},
    {OMX_IndexParamUseBufferType, "OMX_IndexParamUseBufferType"},
    {OMX_IndexParamGetBufferHandleUsage, "OMX_IndexParamGetBufferHandleUsage"},
    {OMX_IndexCodecVideoPortFormat, "OMX_IndexCodecVideoPortFormat"},
    {OMX_IndexParamControlRateConstantQuality, "OMX_IndexParamControlRateConstantQuality"},
    {OMX_IndexParamPassthrough, "OMX_IndexParamPassthrough"},
    {OMX_IndexParamVideoHevc, "OMX_IndexParamVideoHevc"},
};

//static const std::map<OmxIndexCodecVendorExtType, std::string> omxCodecVendorMap = {
//    {OMX_IndexCodecExtChannelAttributes, "OMX_IndexCodecExtChannelAttributes"},
//    {OMX_IndexCodecExtEnableNativeBuffer, "OMX_IndexCodecExtEnableNativeBuffer"},
//};

std::string OmxIndexTypeToString(uint32_t indexType)
{
    auto itIndex = omxIndexTypeMap.find(static_cast<OMX_INDEXTYPE>(indexType));
    auto itIndexExt = omxIndexExtMap.find(static_cast<OMX_INDEXEXTTYPE>(indexType));
    auto itCodecExt = omxCodecExtMap.find(static_cast<OmxIndexCodecExType>(indexType));
//    auto itCodecVendor = omxCodecVendorMap.find(static_cast<OmxIndexCodecVendorExtType>(indexType));
    if (itIndex != omxIndexTypeMap.end()) {
        return itIndex->second;
    } else if (itIndexExt != omxIndexExtMap.end()) {
        return itIndexExt->second;
    } else if (itCodecExt != omxCodecExtMap.end()) {
        return itCodecExt->second;
    }
//    else if (itCodecVendor != omxCodecVendorMap.end()) {
//        return itCodecVendor->second;
//    }
    MEDIA_LOG_W("Not find value, maybe update the map");
    return "null";
}
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif