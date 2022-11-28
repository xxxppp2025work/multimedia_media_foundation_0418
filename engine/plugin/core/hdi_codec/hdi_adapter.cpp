/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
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

#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)

#define HST_LOG_TAG "HdiAdapter"

#include "hdi_adapter.h"
#include "codec_callback_type_stub.h"
#include "codec_omx_ext.h"
#include "hdf_base.h"
#include "hdi_utils.h"
#include "OMX_Audio.h"
#include "OMX_Video.h"
#include "pipeline/core/plugin_attr_desc.h"
#include "plugin/common/plugin_caps_builder.h"
#include "hdi_in_buffer_transfer.h"
#include "hdi_out_buffer_transfer.h"

namespace OHOS {
namespace Media {
namespace Plugin {
CodecComponentManager* g_compManager = nullptr;
constexpr uint32_t DEFAULT_FRAME_RATE = 30 << 16; // 30fps,Q16 format
void UpdateInCaps(const CodecCompCapability& cap, CodecPluginDef& definition)
{
    CapabilityBuilder incapBuilder;
    switch (cap.role) {
        case MEDIA_ROLETYPE_VIDEO_AVC:
            incapBuilder.SetMime(OHOS::Media::MEDIA_MIME_VIDEO_H264);
            incapBuilder.SetVideoBitStreamFormatList({VideoBitStreamFormat::ANNEXB});
            break;
        default:
            incapBuilder.SetMime("video/unknown");
            break;
    }
    definition.inCaps.push_back(incapBuilder.Build());
}

void UpdateOutCaps(const CodecCompCapability& cap, CodecPluginDef& definition)
{
    CapabilityBuilder outcapBuilder;
    outcapBuilder.SetMime(OHOS::Media::MEDIA_MIME_VIDEO_RAW);
    int32_t index = 0;
    std::vector<Plugin::VideoPixelFormat> formats;
    for (index = 0; cap.port.video.supportPixFmts[index] != 0; ++index) {
        auto supportFormat = ConvertPixelFormatFromHdi(cap.port.video.supportPixFmts[index]);
        if (supportFormat != VideoPixelFormat::UNKNOWN) {
            formats.push_back(supportFormat);
        }
    }
    if (index) {
        outcapBuilder.SetVideoPixelFormatList(formats);
    }
    definition.outCaps.push_back(outcapBuilder.Build());
}

bool TranslateVideoDecoderCap(const CodecCompCapability& cap, CodecPluginDef& def)
{
    UpdateInCaps(cap, def);
    UpdateOutCaps(cap, def);
    return true;
}

bool TranslateCapability(const CodecCompCapability& cap, CodecPluginDef& def)
{
    switch (cap.type) {
        case ::CodecType::AUDIO_DECODER:
            break;
        case ::CodecType::VIDEO_DECODER: {
            return TranslateVideoDecoderCap(cap, def);
        }
        case ::CodecType::AUDIO_ENCODER: {
            break;
        }
        case ::CodecType::VIDEO_ENCODER: {
            break;
        }
        default:
            break;
    }
    return false;
}

bool TranslateCapToPluginDef(const CodecCompCapability& capability,
                             CodecPluginDef& def, const std::string& packageName)
{
    if (!Translates(capability.type, def.pluginType)) {
        MEDIA_LOG_E("Codec type of plugin " PUBLIC_LOG_S "." PUBLIC_LOG_S " mismatched",
                    packageName.c_str(), capability.compName);
        return false;
    }
    if (!TranslateCapability(capability, def)) {
        MEDIA_LOG_W("Codec capability of plugin " PUBLIC_LOG_S "." PUBLIC_LOG_S " translate failed",
                    packageName.c_str(), capability.compName);
        return false;
    }
    def.name = packageName + "." + capability.compName;
    def.creator = [] (const std::string& name) -> std::shared_ptr<CodecPlugin> {
        return std::make_shared<HdiAdapter>(name);
    };
    return true;
}

// register
Status RegisterOneCodecPackage(const std::shared_ptr<OHOS::Media::Plugin::Register>& reg,
                               const std::string& packageName)
{
    g_compManager = GetCodecComponentManager();
    if (g_compManager == nullptr) {
        MEDIA_LOG_E("Codec package " PUBLIC_LOG_S " has no valid component manager", packageName.c_str());
        return Status::ERROR_INVALID_DATA;
    }
    std::dynamic_pointer_cast<OHOS::Media::Plugin::PackageRegister>(reg)->
        AddPackage({PLUGIN_INTERFACE_VERSION, packageName, OHOS::Media::Plugin::LicenseType::APACHE_V2});

    int32_t count = g_compManager->GetComponentNum();
    MEDIA_LOG_D("Component number is: " PUBLIC_LOG_D32, count);
    CodecCompCapability capList[count];
    g_compManager->GetComponentCapabilityList(capList, count);
    for (int32_t i = 0; i < count; i++) {
        if (capList[i].type != ::CodecType::VIDEO_DECODER) {
            continue;
        }
        CodecPluginDef definition;
        if (TranslateCapToPluginDef(capList[i], definition, packageName)) {
            definition.rank = 100; // 100 default rank
            definition.codecMode = CodecMode::HARDWARE;
            if (reg->AddPlugin(definition) != Status::OK) {
                MEDIA_LOG_E("Add plugin " PUBLIC_LOG_S " failed", definition.name.c_str());
            }
        }
    }
    MEDIA_LOG_D("Register HDI adapter done");
    return Status::OK;
}

void UnRegisterOneCodecPackage(const std::string& packageName)
{
    CodecComponentManagerRelease();
    g_compManager = nullptr;
}

// hdi adapter callback
int32_t HdiAdapter::EventHandler(CodecCallbackType* self, OMX_EVENTTYPE event, EventInfo* info)
{
    auto hdiAdapter = reinterpret_cast<HdiAdapter*>(info->appData);
    MEDIA_LOG_I("appData: " PUBLIC_LOG_D64 ", eEvent: " PUBLIC_LOG_D32
                ", nData1: " PUBLIC_LOG_U32 ", nData2: " PUBLIC_LOG_U32,
                info->appData, static_cast<int>(event), info->data1, info->data2);
    switch (event) {
        case OMX_EventCmdComplete:
            hdiAdapter->HandleCmdCompleteEvent(info->data1, info->data2); // data2 indicates a state
            break;
        case OMX_EventPortSettingsChanged:
            hdiAdapter->HandlePortSettingsChangedEvent(info->data1);
            break;
        case OMX_EventError:
            hdiAdapter->HandleErrorEvent(info->data1);
            break;
        default:
            break;
    }
    MEDIA_LOG_D("EventHandler-callback end");
    return HDF_SUCCESS;
}

int32_t HdiAdapter::EmptyBufferDone(CodecCallbackType* self, int64_t appData, const OmxCodecBuffer* omxBuffer)
{
    MEDIA_LOG_D("empty omxBuffer done begin");
    auto hdiAdapter = reinterpret_cast<HdiAdapter*>(appData);
    std::shared_ptr<OmxCodecBuffer> bufPtr(const_cast<OmxCodecBuffer*>(omxBuffer));
    hdiAdapter->inBufTransfer_->ReceiveOmxBuffer(omxBuffer->bufferId);
    MEDIA_LOG_D("empty omxBuffer done end");
    return HDF_SUCCESS;
}

int32_t HdiAdapter::FillBufferDone(CodecCallbackType* self, int64_t appData, const OmxCodecBuffer* omxBuffer)
{
    MEDIA_LOG_D("fill buffer done bufferId:" PUBLIC_LOG_U32, omxBuffer->bufferId);
    auto hdiAdapter = reinterpret_cast<HdiAdapter*>(appData);
    std::shared_ptr<Buffer> bufferPtr;
    auto outTransferPtr = std::static_pointer_cast<HdiOutBufferTransfer>(hdiAdapter->outBufTransfer_);
    outTransferPtr->ReleaseBufferReference(omxBuffer->bufferId, bufferPtr);
    bufferPtr->flag = Translate2PluginFlagSet(omxBuffer->flag);
    bufferPtr->pts = omxBuffer->pts;
    hdiAdapter->outBufTransfer_->ReceiveOmxBuffer(omxBuffer->bufferId);
    hdiAdapter->NotifyOutputBufferDone(bufferPtr);
    MEDIA_LOG_D("fill buffer done end");
    return HDF_SUCCESS;
}

HdiAdapter::HdiAdapter(std::string name)
    : CodecPlugin(std::forward<std::string>(name))
{
    MEDIA_LOG_D("codec adapter ctor");
}

HdiAdapter::~HdiAdapter()
{
    if (eventLoop_) {
        eventLoop_->Stop();
    }

    if (inBufTransfer_) {
        inBufTransfer_->Stop();
    }

    if(outBufTransfer_) {
        outBufTransfer_->Stop();
    }

    if (codecCallback_) {
        CodecCallbackTypeStubRelease(codecCallback_);
        codecCallback_ = nullptr;
    }
}

Status HdiAdapter::Init()
{
    MEDIA_LOG_D("codec adapter init begin");
    auto firstDotPos = pluginName_.find_first_of('.');
    MEDIA_LOG_D("pluginName_: " PUBLIC_LOG_S, pluginName_.c_str());
    if (firstDotPos == std::string::npos) {
        MEDIA_LOG_E("create codec handle error with plugin name " PUBLIC_LOG_S ", which is wrong format",
                    pluginName_.c_str());
        return Status::ERROR_UNSUPPORTED_FORMAT;
    }
    componentName_ = pluginName_.substr(firstDotPos + 1); // ComponentCapability.compName
    compManager_ = GetCodecComponentManager();
    codecCallback_ = CodecCallbackTypeStubGetInstance();
    FALSE_RETURN_V_MSG(codecCallback_ != nullptr, Status::ERROR_NULL_POINTER, "create callback_ failed");
    FALSE_RETURN_V_MSG(compManager_ != nullptr, Status::ERROR_NULL_POINTER, "create component manager failed");
    codecCallback_->EventHandler = &HdiAdapter::EventHandler;
    codecCallback_->EmptyBufferDone = &HdiAdapter::EmptyBufferDone;
    codecCallback_->FillBufferDone = &HdiAdapter::FillBufferDone;

    int32_t ret = compManager_->CreateComponent(&codecComp_, &componentId_, const_cast<char*>(componentName_.c_str()),
                                                (int64_t)this, codecCallback_);
    FALSE_RETURN_V_MSG(codecComp_ != nullptr, Status::ERROR_NULL_POINTER,
                       "create component failed, retVal = " PUBLIC_LOG_D32, (int)ret);

    // 获取组件版本号
    (void)memset_s(&verInfo_, sizeof(verInfo_), 0, sizeof(verInfo_));
    ret = codecComp_->GetComponentVersion(codecComp_, &verInfo_);
    FALSE_RETURN_V_MSG_E(ret == HDF_SUCCESS, Status::ERROR_INVALID_DATA,
                         "get component version failed, ret: " PUBLIC_LOG_D32, ret);
    bufferConfigured_ = false;

    inBufTransfer_ = std::make_shared<HdiInBufferTransfer>();
    outBufTransfer_ = std::make_shared<HdiOutBufferTransfer>();
    eventLoop_ = std::make_shared<EventLoop>(this);
    MEDIA_LOG_D("codec adapter init end, component Id = " PUBLIC_LOG_D32, componentId_);
    return Status::OK;
}

Status HdiAdapter::Deinit()
{
    MEDIA_LOG_D("HdiAdapter DeInit Enter");
    FALSE_RETURN_V_MSG_E(Reset() == Status::OK, Status::ERROR_INVALID_DATA, "Reset value failed");
    if (compManager_) {
        auto ret = compManager_->DestroyComponent(componentId_);
        FALSE_RETURN_V_MSG_E(ret == HDF_SUCCESS, Status::ERROR_INVALID_OPERATION,
                             "HDI destroy component failed, ret = " PUBLIC_LOG_S, HdfStatus2String(ret).c_str());
    }

    if (codecComp_) {
        CodecComponentTypeRelease(codecComp_);
        codecComp_ = nullptr;
    }
    if (codecCallback_) {
        CodecCallbackTypeStubRelease(codecCallback_);
        codecCallback_ = nullptr;
    }
    if (compManager_) {
        CodecComponentManagerRelease();
        compManager_ = nullptr;
    }

    MEDIA_LOG_D("HdiAdapter DeInit End;");
    return  Status::OK;
}

Status HdiAdapter::Prepare()
{
    MEDIA_LOG_D("prepare begin");
    FALSE_RETURN_V_MSG(ChangeState(OMX_StateIdle) == Status::OK, Status::ERROR_INVALID_OPERATION, "Change hdi state to idle failed");
    inBufTransfer_->InitOmxBuffers();
    outBufTransfer_->InitOmxBuffers();
    FALSE_RETURN_V_MSG(WaitForState(OMX_StateIdle) == Status::OK, Status::ERROR_INVALID_OPERATION, "Wait hdi state to idle failed");
    MEDIA_LOG_D("prepare end");
    return Status::OK;
}

Status HdiAdapter::Reset()
{
    MEDIA_LOG_D("reset begin");
    Status status;
    inBufTransfer_->ChangePortState(false,true);
    status = inBufTransfer_->Stop();
    FALSE_RETURN_V_MSG(status == Status::OK, status, "inBuffer stop error");
    status = inBufTransfer_->FreeOmxBuffers();
    FALSE_RETURN_V_MSG(status == Status::OK, status, "inBuffer free buffers error");
    outBufTransfer_->ChangePortState(false,true);
    status = outBufTransfer_->Stop();
    FALSE_RETURN_V_MSG(status == Status::OK, status, "outBuffer stop error");
    status = outBufTransfer_->FreeOmxBuffers();
    FALSE_RETURN_V_MSG(status == Status::OK, status, "outBuffer free buffers error");
    status = ChangeState(OMX_StateIdle);
    FALSE_RETURN_V_MSG(status == Status::OK, status, "change state error");
    status = WaitForState(OMX_StateIdle);
    FALSE_RETURN_V_MSG(status == Status::OK, status, "wait for state error");
    width_ = 0;
    height_ = 0;
    stride_ = 0;
    frameRate_ = 0;
    curState_ = OMX_StateInvalid;
    return Status::OK;
}

Status HdiAdapter::Start()
{
    MEDIA_LOG_D("start begin");
    FALSE_RETURN_V_MSG_E(ChangeState(OMX_StateExecuting) == Status::OK, Status::ERROR_WRONG_STATE,
                         "Change omx state to executing failed");
    FALSE_RETURN_V_MSG_E(WaitForState(OMX_StateExecuting) == Status::OK, Status::ERROR_WRONG_STATE,
                         "Wait omx state to executing failed");
    eventLoop_->Start();
    inBufTransfer_->Start();
    outBufTransfer_->Start();
    MEDIA_LOG_D("start end");
    return Status::OK;
}

Status HdiAdapter::Stop()
{
    if (eventLoop_) {
        eventLoop_->Stop();
    }
    MEDIA_LOG_D("HdiAdapter Stop Enter");
    inBufTransfer_->Stop();
    outBufTransfer_->Stop();
    MEDIA_LOG_D("HdiAdapter Stop End");
    return Status::OK;
}

Status HdiAdapter::GetParameter(Plugin::Tag tag, ValueType& value)
{
    MEDIA_LOG_D("GetParameter begin");
    switch (tag) {
        case Tag::REQUIRED_OUT_BUFFER_CNT:
            outBufTransfer_->GetBufferParam(BufferAttribute::BUFFER_COUNT, value);
            break;
        case Tag::REQUIRED_OUT_BUFFER_SIZE:
            outBufTransfer_->GetBufferParam(BufferAttribute::BUFFER_SIZE, value);
            break;
        default:
            MEDIA_LOG_W("ignore this tag: " PUBLIC_LOG_S, Pipeline::Tag2String(tag));
            break;
    }
    return Status::OK;
}

Status HdiAdapter::SetParameter(Plugin::Tag tag, const ValueType& value)
{
    MEDIA_LOG_D("SetParameter begin");
    switch (tag) {
        case Tag::VIDEO_WIDTH:
            width_ = Plugin::AnyCast<uint32_t>(value);
            stride_ = AlignUp(width_, 16); // 16 byte alignment
            break;
        case Tag::VIDEO_HEIGHT:
            height_ = Plugin::AnyCast<uint32_t>(value);
            break;
        case Tag::VIDEO_PIXEL_FORMAT:
            pixelFormat_ = Plugin::AnyCast<VideoPixelFormat>(value);
            break;
        case Tag::VIDEO_FRAME_RATE:
            frameRate_ = Plugin::AnyCast<uint32_t>(value);
            break;
        default:
            MEDIA_LOG_W("ignore this tag: " PUBLIC_LOG_S, Pipeline::Tag2String(tag));
            break;
    }
    if (width_ != 0 && height_ != 0 && pixelFormat_ != VideoPixelFormat::UNKNOWN && !bufferConfigured_) {
        if (frameRate_ == 0) {
            frameRate_ = DEFAULT_FRAME_RATE;
        }
        FALSE_RETURN_V_MSG_E(ConfigOmx() == Status::OK, Status::ERROR_INVALID_OPERATION, "Configure omx failed");
    }
    MEDIA_LOG_D("SetParameter end");
    return Status::OK;
}

std::shared_ptr<Plugin::Allocator> HdiAdapter::GetAllocator()
{
    MEDIA_LOG_D("GetAllocator begin");
    return nullptr;
}

Status HdiAdapter::SetCallback(Callback* cb)
{
    MEDIA_LOG_D("SetCallback begin");
    callback_ = cb;
    return Status::OK;
}

Status HdiAdapter::QueueInputBuffer(const std::shared_ptr<Plugin::Buffer>& inputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_DD("queue input buffer begin");
    if (inputBuffer->IsEmpty() && !(inputBuffer->flag & BUFFER_FLAG_EOS)) {
        MEDIA_LOG_E("empty input buffer without eos flag");
        return Status::ERROR_INVALID_DATA;
    }
    inBufTransfer_->ReceiveBuffer(inputBuffer);
    NotifyInputBufferDone(inputBuffer);
    return Status::OK;
}

Status HdiAdapter::QueueOutputBuffer(const std::shared_ptr<Plugin::Buffer>& outputBuffer, int32_t timeoutMs)
{
    MEDIA_LOG_DD("Queue output buffer begin");
    return outBufTransfer_->ReceiveBuffer(outputBuffer);
}

Status HdiAdapter::Flush()
{
    MEDIA_LOG_D("HdiAdapter Flush begin");
    inBufTransfer_->Flush(true);
    outBufTransfer_->Flush(true);
    inBufTransfer_->WaitFlushed();
    outBufTransfer_->WaitFlushed();
    MEDIA_LOG_D("HdiAdapter Flush end");
    return Status::OK;
}

Status HdiAdapter::SetDataCallback(DataCallback* dataCallback)
{
    MEDIA_LOG_D("SetDataCallback begin");
    dataCallback_ = dataCallback;
    return Status::OK;
}

void HdiAdapter::NotifyInputBufferDone(const std::shared_ptr<Buffer>& input)
{
    if (dataCallback_ != nullptr) {
        dataCallback_->OnInputBufferDone(input);
    }
    MEDIA_LOG_DD("NotifyInputBufferDone end");
}

void HdiAdapter::NotifyOutputBufferDone(const std::shared_ptr<Buffer>& output)
{
    if (dataCallback_ != nullptr) {
        dataCallback_->OnOutputBufferDone(output);
    }
    MEDIA_LOG_DD("NotifyOutputBufferDone end");
}

Status HdiAdapter::ConfigOmx()
{
    MEDIA_LOG_D("ConfigOmx begin");
    Status ret = Status::OK;
    ret = ConfigInPortVideoFormat();
    FALSE_RETURN_V_MSG(ret == Status::OK, ret, "failed exec ConfigInPortVideoFormat()");
    ret = ConfigOutPortBufType();
    FALSE_RETURN_V_MSG(ret == Status::OK, ret, "failed exec ConfigOutPortBufType()");

    ret = ConfigOmxPortDefine(PortIndex::PORT_INDEX_INPUT);
    FALSE_RETURN_V_MSG(ret == Status::OK, ret, "ConfigOmxPortDefine of INPUT failed, retVal = " PUBLIC_LOG_D32, ret);
    ret = ConfigOmxPortDefine(PortIndex::PORT_INDEX_OUTPUT);
    FALSE_RETURN_V_MSG(ret == Status::OK, ret, "ConfigOmxPortDefine of OUTPUT failed, retVal = " PUBLIC_LOG_D32, ret);
    Status status;
    status = inBufTransfer_->Init(codecComp_, PortIndex::PORT_INDEX_INPUT, verInfo_);
    FALSE_RETURN_V_MSG_E(status==Status::OK, status, "init inBufTransfer error, status:" PUBLIC_LOG_D32, status);
    status = outBufTransfer_->Init(codecComp_, PortIndex::PORT_INDEX_OUTPUT, verInfo_);
    FALSE_RETURN_V_MSG_E(status==Status::OK, status, "init outBufTransfer error, status:" PUBLIC_LOG_D32, status);
    bufferConfigured_ = true;
    MEDIA_LOG_D("ConfigOmx end");
    return ret;
}

Status HdiAdapter::ConfigOmxPortDefine(PortIndex portIndex)
{
    int32_t ret = HDF_SUCCESS;
    MEDIA_LOG_D("ConfigOmxPortDefine begin, PortIndex: " PUBLIC_LOG_S, PortIndex2String(portIndex).c_str());
    MEDIA_LOG_D("width_: " PUBLIC_LOG_U32 ", height_: " PUBLIC_LOG_U32 ", stride_: " PUBLIC_LOG_D32,
                width_, height_, stride_);
    OMX_PARAM_PORTDEFINITIONTYPE portDef;
    InitOmxParam(portDef, verInfo_);
    portDef.nPortIndex = (uint32_t)portIndex;

    // Get other default value, cause InitOmxParam set value = 0
    ret = codecComp_->GetParameter(codecComp_, OMX_IndexParamPortDefinition, (int8_t*) &portDef, sizeof(portDef));
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret),
                       "GetParameter failed, retVal = " PUBLIC_LOG_D32, ret);
    MEDIA_LOG_I("eCompressionFormat = " PUBLIC_LOG_D32 ", eColorFormat = " PUBLIC_LOG_D32,
                portDef.format.video.eCompressionFormat, portDef.format.video.eColorFormat);
    if (portIndex == PortIndex::PORT_INDEX_INPUT) {
        portDef.format.video.eCompressionFormat = OMX_VIDEO_CodingAVC;
    } else {
        switch (pixelFormat_) {
            case VideoPixelFormat::NV12:
                portDef.format.video.eColorFormat = OMX_COLOR_FormatYUV420SemiPlanar;
                break;
            default:
                MEDIA_LOG_E("Current color format not support, pixelFormat: " PUBLIC_LOG_U32, pixelFormat_);
                break;
        }
    }
    portDef.format.video.nFrameWidth = width_;
    portDef.format.video.nFrameHeight = height_;
    portDef.format.video.nStride = stride_;
    portDef.format.video.nSliceHeight = height_;
    ret = codecComp_->SetParameter(codecComp_, OMX_IndexParamPortDefinition, (int8_t*) &portDef, sizeof(portDef));
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret),
                       "SetParameter failed, ret = " PUBLIC_LOG_D32, ret);
    MEDIA_LOG_D("ConfigOmxPortDefine end");
    return TransHdiRetVal2Status(ret);
}

Status HdiAdapter::ConfigInPortVideoFormat()
{
    // 设置输入数据为H264编码
    int32_t ret = HDF_SUCCESS;
    OMX_VIDEO_PARAM_PORTFORMATTYPE videoFormat;
    InitOmxParam(videoFormat, verInfo_);
    videoFormat.nPortIndex = (uint32_t)PortIndex::PORT_INDEX_INPUT;
    ret = codecComp_->GetParameter(codecComp_, OMX_IndexParamVideoPortFormat,
                                   (int8_t *)&videoFormat, sizeof(videoFormat));
    FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret),
                       "GetParameter OMX_IndexParamVideoPortFormat failed, ret = " PUBLIC_LOG_D32, ret);
    MEDIA_LOG_D("set Format PORT_INDEX_INPUT eCompressionFormat = " PUBLIC_LOG_D32 ", eColorFormat = " PUBLIC_LOG_D32,
                videoFormat.eCompressionFormat, videoFormat.eColorFormat);
    if (frameRate_ == 0) {
        frameRate_ = DEFAULT_FRAME_RATE;
    }
    videoFormat.xFramerate = frameRate_;
    if (componentName_ == "OMX.rk.video_decoder.avc") { // HdiAdapter.OMX.rk.video_decoder.avc
        videoFormat.eCompressionFormat = OMX_VIDEO_CodingAVC;
    } else {
        MEDIA_LOG_E("Can not enable this compression format");
        return Status::ERROR_INVALID_DATA;
    }
    ret = codecComp_->SetParameter(codecComp_, OMX_IndexParamVideoPortFormat,
                                   (int8_t *)&videoFormat, sizeof(videoFormat));
    FALSE_LOG_MSG(ret == HDF_SUCCESS, "SetParameter OMX_IndexParamVideoPortFormat failed, ret = " PUBLIC_LOG_D32, ret);
    return TransHdiRetVal2Status(ret);
}

Status HdiAdapter::ConfigOutPortBufType()
{
    int32_t ret = HDF_SUCCESS;
    UseBufferType type;
    InitHdiParam(type, verInfo_);
    type.portIndex = (uint32_t)PortIndex::PORT_INDEX_OUTPUT;
    type.bufferType = CODEC_BUFFER_TYPE_HANDLE;
    ret = codecComp_->SetParameter(codecComp_, OMX_IndexParamUseBufferType, (int8_t *)&type, sizeof(type));
    FALSE_LOG_MSG(ret == HDF_SUCCESS, "PORT_INDEX_OUTPUT, bufferTypes: " PUBLIC_LOG_D32 ", ret: " PUBLIC_LOG_S,
                  type.bufferType, HdfStatus2String(ret).c_str());
    MEDIA_LOG_D("ConfigOutPortBufType end");
    return TransHdiRetVal2Status(ret);
}

void HdiAdapter::WaitForEvent(OMX_U32 cmd)
{
    MEDIA_LOG_D("WaitForEvent begin");
    OSAL::ScopedLock lock(mutex_);
    auto newCmd = static_cast<int32_t>(cmd);
    MEDIA_LOG_D("Wait eventdone:" PUBLIC_LOG_D32 ", lastcmd:" PUBLIC_LOG_D32 ", cmd:" PUBLIC_LOG_U32,
                eventDone_, lastCmd_, cmd);
    cond_.Wait(lock, [this, &newCmd]() { return eventDone_ && (lastCmd_ == newCmd || lastCmd_ == -1); });
    eventDone_ = false;
    MEDIA_LOG_D("WaitForEvent end");
}

Status HdiAdapter::WaitForState(OMX_STATETYPE state)
{
    MEDIA_LOG_D("WaitForState begin");
    WaitForEvent(OMX_CommandStateSet);
    if (curState_ != state) {
        MEDIA_LOG_E("Wait state failed");
        return Status::ERROR_WRONG_STATE;
    }
    MEDIA_LOG_D("WaitForState end");
    return Status::OK;
}

Status HdiAdapter::ChangeState(OMX_STATETYPE state)
{
    MEDIA_LOG_I("change state from " PUBLIC_LOG_S " to " PUBLIC_LOG_S,
                OmxStateToString(targetState_).c_str(), OmxStateToString(state).c_str());
    if (targetState_ != state && curState_ != state) {
        if (codecComp_ && codecComp_->SendCommand) {
            auto ret = codecComp_->SendCommand(codecComp_, OMX_CommandStateSet, state, nullptr, 0);
            FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, Status::ERROR_UNKNOWN, "ChangeState failed");
            targetState_ = state;
        }
    }
    MEDIA_LOG_D("change state end");
    return Status::OK;
}

void HdiAdapter::HandleCmdCompleteEvent(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("HandleCmdCompleteEvent begin");
    OSAL::ScopedLock lock(mutex_);
    lastCmd_ = static_cast<int>(data1);
    switch (data1) {
        case OMX_CommandStateSet:
            HandleEventStateSet(data1, data2);
            break;
        case OMX_CommandFlush:
            HandleEventFlush(data1, data2);
            break;
        case OMX_CommandPortDisable:
            HandleChangePortStateComplete(data2, false);
            break;
        case OMX_CommandPortEnable:
            HandleChangePortStateComplete(data2, true);
            break;
        default:
            break;
    }
    eventDone_ = true;
    cond_.NotifyAll();
    MEDIA_LOG_D("HandelCmdCompleteEvent end");
}

void HdiAdapter::HandleEventStateSet(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("HandelEventStateSet-callback begin");
    lastCmd_ = static_cast<int>(data1);
    MEDIA_LOG_I("change curState from " PUBLIC_LOG_S " to " PUBLIC_LOG_S,
                OmxStateToString(curState_).c_str(), OmxStateToString(static_cast<OMX_STATETYPE>(data2)).c_str());
    curState_ = static_cast<OMX_STATETYPE>(data2);
    MEDIA_LOG_D("HandelEventStateSet-callback end");
}

void HdiAdapter::HandleEventFlush(OMX_U32 data1, OMX_U32 data2)
{
    MEDIA_LOG_D("HandleEventFlush begin, data1: " PUBLIC_LOG_U32 ", data2: " PUBLIC_LOG_U32, data1, data2);
    lastCmd_ = static_cast<int>(data1);
    if (data2 == static_cast<uint32_t>(PortIndex::PORT_INDEX_INPUT)) {
        inBufTransfer_->Flush(false);
    } else {
        outBufTransfer_->Flush(false);
    }
    MEDIA_LOG_D("HandelEventFlush end");
}

void HdiAdapter::HandleErrorEvent(OMX_U32 data1)
{
    lastCmd_ = -1;
    eventDone_ = true;
    cond_.NotifyAll();
    MEDIA_LOG_E("Hdi execution error, error code: " PUBLIC_LOG_D32, static_cast<int32_t>(data1));

}

Status HdiAdapter::HandleChangePortStateComplete(OMX_U32 data2, bool isActive)
{
    MEDIA_LOG_D("HandleChangePortStateComplete, data2:" PUBLIC_LOG_U32 " isActive:"  PUBLIC_LOG_U32, data2, isActive);
    if (data2 == static_cast<OMX_U32>(PortIndex::PORT_INDEX_INPUT)) {
        inBufTransfer_->ChangePortState(isActive, false);
    } else {
        outBufTransfer_->ChangePortState(isActive, false);
    }
    return Status::OK;
}

Status HdiAdapter::HandlePortSettingsChangedEvent(OMX_U32 data1)
{
    MEDIA_LOG_D("HandlePortSettingsChangeEvent,data1: " PUBLIC_LOG_U32 , data1);
    if (data1 == static_cast<OMX_U32>(PortIndex::PORT_INDEX_OUTPUT)) {
        OMX_PARAM_PORTDEFINITIONTYPE portDef;
        InitOmxParam(portDef, verInfo_);
        portDef.nPortIndex = static_cast<uint32_t>(data1);
        auto ret = codecComp_->GetParameter(codecComp_, OMX_IndexParamPortDefinition, (int8_t*) &portDef, sizeof(portDef));
        FALSE_RETURN_V_MSG(ret == HDF_SUCCESS, TransHdiRetVal2Status(ret),
                           "GetParameter failed, retVal = " PUBLIC_LOG_D32, ret);
        bool resolutionChanged = width_ != portDef.format.video.nFrameWidth || height_ != portDef.format.video.nFrameHeight;
        width_ = portDef.format.video.nFrameWidth;
        height_ = portDef.format.video.nFrameHeight;
        stride_ = portDef.format.video.nStride;
        outBufTransfer_->InitBufferMeta();
        if (resolutionChanged) {
            eventLoop_->AddTask({EventTaskType::RESOLUTION_CHANGE , {PortIndex::PORT_INDEX_OUTPUT}});
        }
    }
    MEDIA_LOG_D("HandlePortSettingsChangeEvent end");
    return Status::OK;
}

Status HdiAdapter::HandleResolutionChange(PortIndex portIndex) {
    MEDIA_LOG_D("HandleResolutionChange begin");
    auto bufTransfer = portIndex == PortIndex::PORT_INDEX_INPUT ? inBufTransfer_ : outBufTransfer_;
    bufTransfer->ChangePortState(false, true);
    bufTransfer->FreeOmxBuffers();
    bufTransfer->WaitPortState(PortState::DEACTIVATED);
    bufTransfer->FreeBuffers();
    Plugin::TagMap params;
    params.Insert<Tag::VIDEO_WIDTH>(width_);
    params.Insert<Tag::VIDEO_HEIGHT>(height_);
    params.Insert<Tag::VIDEO_PIXEL_FORMAT>(pixelFormat_);
    callback_->OnEvent(PluginEvent{PluginEventType::RESOLUTION_CHANGE, params, "resolution changed"});
    bufTransfer->ChangePortState(true, true);
    bufTransfer->InitOmxBuffers();
    bufTransfer->WaitPortState(PortState::ACTIVATED);
    bufTransfer->Start();
    MEDIA_LOG_D("HandleResolutionChange end");
    return Status::OK;
}

HdiAdapter::EventLoop::EventLoop(HdiAdapter* hdiAdapterPtr)
: Task("HdiEventLoop"), taskQueue_("HdiEventTaskQueue"), hdiAdapter_(hdiAdapterPtr){
    MEDIA_LOG_D("EventLoop ctor");
}

void HdiAdapter::EventLoop::DoTask() {
    auto eventTask = taskQueue_.Pop();
    switch (eventTask.type) {
        case EventTaskType::RESOLUTION_CHANGE:{
            if (hdiAdapter_) {
                auto portIndex = AnyCast<PortIndex>(eventTask.param);
                hdiAdapter_->HandleResolutionChange(portIndex);
            }
            break;
        }
        default:
            break;
    }
}

void HdiAdapter::EventLoop::Stop() {
    taskQueue_.SetActive(false);
    Task::Stop();
}

void HdiAdapter::EventLoop::AddTask(const EventTask& eventTask) {
    MEDIA_LOG_I("add task");
    taskQueue_.Push(eventTask);
}
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif