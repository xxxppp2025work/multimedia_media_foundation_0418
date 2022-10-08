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

#if !defined(OHOS_LITE) && defined(VIDEO_SUPPORT)

#define HST_LOG_TAG "SurfaceSinkPlugin"

#include "surface_sink_plugin.h"
#include <functional>
#include <algorithm>
//#include "string_ex.h"
//#include "param_wrapper.h"
//#include "surface_buffer_impl.h"
#include "securec.h"
#include "foundation/log.h"
#include "utils/constants.h"
#include "plugin/common/surface_memory.h"

namespace {
using namespace OHOS::Media::Plugin;
using namespace VidSurfaceSinkPlugin;
constexpr uint32_t DEFAULT_BUFFER_NUM = 10;
constexpr int32_t DEFAULT_STRIDE_ALIGN = 16;

std::shared_ptr<VideoSinkPlugin> VideoSinkPluginCreator(const std::string& name)
{
    return std::make_shared<SurfaceSinkPlugin>(name);
}

Status SurfaceSinkRegister(const std::shared_ptr<Register>& reg)
{
    VideoSinkPluginDef definition;
    definition.name = "surface_sink";
    definition.rank = 100; // 100
    Capability cap(OHOS::Media::MEDIA_MIME_VIDEO_RAW);
    cap.AppendDiscreteKeys<VideoPixelFormat>(
        Capability::Key::VIDEO_PIXEL_FORMAT,
        {/*VideoPixelFormat::RGBA, */VideoPixelFormat::NV12});
    definition.inCaps.emplace_back(cap);
    definition.creator = VideoSinkPluginCreator;
    return reg->AddPlugin(definition);
}

PLUGIN_DEFINITION(StdVideoSurfaceSink, LicenseType::APACHE_V2, SurfaceSinkRegister, [] {});
} // namespace

namespace OHOS {
namespace Media {
namespace Plugin {
namespace VidSurfaceSinkPlugin {
static PixelFormat TranslatePixelFormatToSurface(const VideoPixelFormat pixelFormat)
{
    PixelFormat surfaceFormat = PixelFormat::PIXEL_FMT_BUTT;
    switch (pixelFormat) {
        case VideoPixelFormat::YUV420P:
            surfaceFormat = PixelFormat::PIXEL_FMT_YCBCR_420_P;
            break;
        case VideoPixelFormat::YUYV422:
            surfaceFormat = PixelFormat::PIXEL_FMT_YUYV_422_PKG;
            break;
        case VideoPixelFormat::RGBA:
            surfaceFormat = PixelFormat::PIXEL_FMT_RGBA_8888;
            break;
        case VideoPixelFormat::BGRA:
            surfaceFormat = PixelFormat::PIXEL_FMT_BGRA_8888;
            break;
        case VideoPixelFormat::YUV422P:
            surfaceFormat = PixelFormat::PIXEL_FMT_YUV_422_I;
            break;
        case VideoPixelFormat::ARGB:
        case VideoPixelFormat::ABGR:
        case VideoPixelFormat::RGB24:
        case VideoPixelFormat::BGR24:
        case VideoPixelFormat::YUV444P:
        case VideoPixelFormat::YUV410P:
        case VideoPixelFormat::YUV411P:
        case VideoPixelFormat::GRAY8:
        case VideoPixelFormat::MONOWHITE:
        case VideoPixelFormat::MONOBLACK:
        case VideoPixelFormat::PAL8:
        case VideoPixelFormat::YUVJ420P:
        case VideoPixelFormat::YUVJ422P:
        case VideoPixelFormat::YUVJ444P:
            break;
        case VideoPixelFormat::NV12:
            surfaceFormat = PixelFormat::PIXEL_FMT_YCBCR_420_SP;
            break;
        case VideoPixelFormat::NV21:
            surfaceFormat = PixelFormat::PIXEL_FMT_YCRCB_420_SP;
            break;
        default:
            break;
    }
    return surfaceFormat;
}

static VideoPixelFormat TranslatePixelFormatfromSurface(PixelFormat pixelFormat)
{
    VideoPixelFormat videoPixelFormat = VideoPixelFormat::UNKNOWN;
    switch (pixelFormat) {
        case PixelFormat::PIXEL_FMT_YCBCR_420_P:
            videoPixelFormat = VideoPixelFormat::YUV420P;
            break;
        case PixelFormat::PIXEL_FMT_YUYV_422_PKG:
            videoPixelFormat = VideoPixelFormat::YUYV422;
            break;
        case PixelFormat::PIXEL_FMT_RGBA_8888:
            videoPixelFormat = VideoPixelFormat::RGBA;
            break;
        case PixelFormat::PIXEL_FMT_BGRA_8888:
            videoPixelFormat = VideoPixelFormat::BGRA;
            break;
        case PixelFormat::PIXEL_FMT_YUV_422_I:
            videoPixelFormat = VideoPixelFormat::YUV422P;
            break;
        case PixelFormat::PIXEL_FMT_YCBCR_420_SP:
            videoPixelFormat = VideoPixelFormat::NV12;
            break;
        case PixelFormat::PIXEL_FMT_YCRCB_420_SP:
            videoPixelFormat = VideoPixelFormat::NV21;
            break;
        default:
            break;
    }
    return videoPixelFormat;
}

SurfaceSinkPlugin::SurfaceSinkPlugin(std::string name)
    : VideoSinkPlugin(std::move(name)),
      maxSurfaceNum_(DEFAULT_BUFFER_NUM),
      needConvFormat_(false)
{
}

Status SurfaceSinkPlugin::Init()
{
    std::weak_ptr<SurfaceSinkPlugin> weakPtr(shared_from_this());
    // must get the surface_ from app
    if (surface_ == nullptr) {
        OSAL::ScopedLock lock(mutex_);
        surfaceCond_.Wait(lock, [this] { return surface_ != nullptr; });
    }
#ifdef DUMP_RAW_DATA
    dumpFd_ = std::fopen("./vsink_out.dat", "wb");
#endif
    MEDIA_LOG_D("get surface success");
    return Status::OK;
}

Status SurfaceSinkPlugin::Deinit()
{
#ifdef DUMP_RAW_DATA
    if (dumpFd_) {
        std::fclose(dumpFd_);
        dumpFd_ = nullptr;
    }
#endif
    surface_ = nullptr;
    return Status::OK;
}

Status SurfaceSinkPlugin::Prepare()
{
    FALSE_RETURN_V_MSG_E(surface_ != nullptr && mAllocator_ != nullptr,
                         Status::ERROR_UNKNOWN, "need surface config first");
    FALSE_RETURN_V_MSG_E(surface_->SetQueueSize(maxSurfaceNum_) == OHOS::SurfaceError::SURFACE_ERROR_OK,
                         Status::ERROR_UNKNOWN, "surface SetQueueSize fail");
    PixelFormat pluginFmt = TranslatePixelFormatToSurface(Ffmpeg::ConvertPixelFormatFromFFmpeg(dstPixelFormat_));
    if (pluginFmt == PixelFormat::PIXEL_FMT_BUTT) {
        MEDIA_LOG_E("surface can not support pixel format: " PUBLIC_LOG_U32, static_cast<uint32_t>(dstPixelFormat_));
        return Status::ERROR_UNKNOWN;
    }
    if (srcPixelFormat_ != dstPixelFormat_) {
        MEDIA_LOG_D("plugin format: " PUBLIC_LOG_U32 " is diff from surface format: " PUBLIC_LOG_U32,
                    static_cast<uint32_t>(srcPixelFormat_), static_cast<uint32_t>(dstPixelFormat_));
        // need to convert pixel format when write
        needConvFormat_ = true;
    }
    MEDIA_LOG_D("Prepare success");
    return Status::OK;
}

Status SurfaceSinkPlugin::Reset()
{
    MEDIA_LOG_D("Reset success");
#ifdef DUMP_RAW_DATA
    if (dumpFd_) {
        std::fclose(dumpFd_);
        dumpFd_ = nullptr;
    }
#endif
    return Status::OK;
}

Status SurfaceSinkPlugin::Start()
{
    MEDIA_LOG_D("Start success");
    return Status::OK;
}

Status SurfaceSinkPlugin::Stop()
{
    MEDIA_LOG_D("Stop success");
    if (surface_) {
        surface_->CleanCache();
    }
    return Status::OK;
}

Status SurfaceSinkPlugin::GetParameter(Tag tag, ValueType& value)
{
    return Status::ERROR_UNIMPLEMENTED;
}

Status SurfaceSinkPlugin::SetParameter(Tag tag, const ValueType& value)
{
    OSAL::ScopedLock lock(mutex_);
    switch (tag) {
        case Tag::VIDEO_WIDTH: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                width_ = Plugin::AnyCast<uint32_t>(value);
                MEDIA_LOG_D("width_: " PUBLIC_LOG_U32, width_);
                if (mAllocator_ && width_ && height_ && dstPixelFormat_ != AVPixelFormat::AV_PIX_FMT_NONE) {
                    uint64_t usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA;
                    mAllocator_->Config(static_cast<int32_t>(width_), static_cast<int32_t>(height_), usage,
                                        dstPixelFormat_, DEFAULT_STRIDE_ALIGN, 0);
                }
            }
            break;
        }
        case Tag::VIDEO_HEIGHT: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                height_ = Plugin::AnyCast<uint32_t>(value);
                MEDIA_LOG_D("height_: " PUBLIC_LOG_U32, height_);
                if (mAllocator_ && width_ && height_ && dstPixelFormat_ != AVPixelFormat::AV_PIX_FMT_NONE) {
                    uint64_t usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA;
                    mAllocator_->Config(static_cast<int32_t>(width_), static_cast<int32_t>(height_), usage,
                                        dstPixelFormat_, DEFAULT_STRIDE_ALIGN, 0);
                }
            }
            break;
        }
        case Tag::VIDEO_PIXEL_FORMAT: {
            if (value.SameTypeWith(typeid(VideoPixelFormat))) {
                srcPixelFormat_ = Ffmpeg::ConvertPixelFormatToFFmpeg(Plugin::AnyCast<VideoPixelFormat>(value));
                MEDIA_LOG_D("pixelFormat: " PUBLIC_LOG_U32, static_cast<uint32_t>(srcPixelFormat_));
                if (mAllocator_ && width_ && height_ && dstPixelFormat_ != AVPixelFormat::AV_PIX_FMT_NONE) {
                    uint64_t usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA;
                    mAllocator_->Config(static_cast<int32_t>(width_), static_cast<int32_t>(height_), usage,
                                        dstPixelFormat_, DEFAULT_STRIDE_ALIGN, 0);
                }
            }
            break;
        }
        case Tag::VIDEO_SURFACE: {
            if (value.SameTypeWith(typeid(sptr<Surface>))) {
                surface_ = Plugin::AnyCast<sptr<Surface>>(value);
                if (!surface_) {
                    MEDIA_LOG_E("surface is null");
                    return Status::ERROR_INVALID_PARAMETER;
                }

                dstPixelFormat_ = Ffmpeg::ConvertPixelFormatToFFmpeg(TranslatePixelFormatfromSurface(
                    static_cast<PixelFormat>(std::stoi(surface_->GetUserData("SURFACE_FORMAT")))));
                MEDIA_LOG_E("Height-Width-Usage[" PUBLIC_LOG_U32 "," PUBLIC_LOG_U32 ","  PUBLIC_LOG_U32 "]",
                            surface_->GetDefaultHeight(),  surface_->GetDefaultWidth(),  static_cast<uint32_t>(dstPixelFormat_));
                mAllocator_ = std::make_shared<SurfaceAllocator>(surface_);
                if (mAllocator_ && width_ && height_ && dstPixelFormat_ != AVPixelFormat::AV_PIX_FMT_NONE) {
                    uint64_t usage = BUFFER_USAGE_CPU_READ | BUFFER_USAGE_CPU_WRITE | BUFFER_USAGE_MEM_DMA;
                    mAllocator_->Config(static_cast<int32_t>(width_), static_cast<int32_t>(height_), usage,
                                        dstPixelFormat_, DEFAULT_STRIDE_ALIGN, 0);
                }
                surfaceCond_.NotifyAll();
            }
            break;
        }
        case Tag::VIDEO_MAX_SURFACE_NUM: {
            if (value.SameTypeWith(typeid(uint32_t))) {
                auto bufferNum = Plugin::AnyCast<uint32_t>(value);
                if (bufferNum < DEFAULT_BUFFER_NUM) {
                    maxSurfaceNum_ = bufferNum;
                }
                MEDIA_LOG_D("maxSurfaceNum_: " PUBLIC_LOG_U32, maxSurfaceNum_);
            }
            break;
        }
        default:
            MEDIA_LOG_I("Unknown key");
            break;
    }
    return Status::OK;
}

std::shared_ptr<Allocator> SurfaceSinkPlugin::GetAllocator()
{
    return mAllocator_;
}

Status SurfaceSinkPlugin::SetCallback(Callback* cb)
{
    return Status::ERROR_UNIMPLEMENTED;
}

Status SurfaceSinkPlugin::Pause()
{
    return Status::OK;
}

Status SurfaceSinkPlugin::Resume()
{
    return Status::OK;
}

bool SurfaceSinkPlugin::IsFormatYUV()
{
    auto pixelFmt = Ffmpeg::ConvertPixelFormatFromFFmpeg(srcPixelFormat_);
    return pixelFmt == VideoPixelFormat::YUV420P;
}

bool SurfaceSinkPlugin::IsFormatNV()
{
    auto pixelFmt = Ffmpeg::ConvertPixelFormatFromFFmpeg(srcPixelFormat_);
    return pixelFmt == VideoPixelFormat::NV12 || pixelFmt == VideoPixelFormat::NV21;
}

bool SurfaceSinkPlugin::IsFormatRGB()
{
    auto pixelFmt = Ffmpeg::ConvertPixelFormatFromFFmpeg(srcPixelFormat_);
    switch (pixelFmt) {
        case VideoPixelFormat::RGBA:
        case VideoPixelFormat::ARGB:
        case VideoPixelFormat::ABGR:
        case VideoPixelFormat::BGRA:
        case VideoPixelFormat::RGB24:
        case VideoPixelFormat::BGR24:
            return true;
        default:
            return false;
    }
}
void SurfaceSinkPlugin::GetNVData(uint8_t** data) const
{

    auto ySize = srcLineSize_[0] * static_cast<int32_t>(AlignUp(height_, 16)); // 16
    MEDIA_LOG_D("lineSize[0]: " PUBLIC_LOG_D32 ", lineSize[1]: " PUBLIC_LOG_D32 ", ySize: " PUBLIC_LOG_D32,
                srcLineSize_[0], srcLineSize_[1], ySize);
    data[1] = data[0] + ySize;
}

void SurfaceSinkPlugin::GetYUVData(uint8_t** data) const
{
    auto ySize = srcLineSize_[0] * static_cast<int32_t>(AlignUp(width_, 16)); // 16
    auto uvSize = srcLineSize_[1] * static_cast<int32_t>(AlignUp(height_, 16)) / 2; // 2, 16
    data[1] = data[0] + ySize;
    data[2] = data[1] + uvSize; // 2
}

Status SurfaceSinkPlugin::UpdateSurfaceBuffer(sptr<SurfaceBuffer> surfaceBuffer, int32_t fence)
{
    OHOS::BufferFlushConfig flushConfig = {
        {0, 0, surfaceBuffer->GetWidth(), surfaceBuffer->GetHeight()},
    };
    auto res = surface_->FlushBuffer(surfaceBuffer, fence, flushConfig);
    if (res != OHOS::SurfaceError::SURFACE_ERROR_OK) {
        MEDIA_LOG_W("surface FlushBuffer fail: " PUBLIC_LOG_D32, res);
        res = surface_->CancelBuffer(surfaceBuffer);
        FALSE_RETURN_V_MSG_W(res == OHOS::SurfaceError::SURFACE_ERROR_OK, Status::ERROR_UNKNOWN,
                             "surface CancelBuffer fail: " PUBLIC_LOG_D32, res);
    }
    return Status::OK;
}

Status SurfaceSinkPlugin::Write(const std::shared_ptr<Buffer>& inputInfo)
{
    MEDIA_LOG_D("SurfaceSink write begin");
    if (inputInfo == nullptr || inputInfo->IsEmpty()) {
        return Status::ERROR_INVALID_PARAMETER;
    }
    auto memory = inputInfo->GetMemory();
    FALSE_RETURN_V_MSG_E(memory != nullptr, Status::ERROR_NULL_POINTER, "GetMemory fail");
    FALSE_RETURN_V_MSG_E(memory->GetMemoryType() == MemoryType::SURFACE_BUFFER, Status::ERROR_INVALID_PARAMETER,
                         "memory type is not SURFACE_BUFFER");
    std::shared_ptr<SurfaceMemory> surfaceMemory = ReinterpretPointerCast<SurfaceMemory>(memory);
    auto surfaceBuffer = surfaceMemory->GetSurfaceBuffer();
    FALSE_RETURN_V_MSG_E(surfaceBuffer != nullptr, Status::ERROR_NULL_POINTER, "surfaceBuffer is NULL");
#ifdef DUMP_RAW_DATA
    if (dumpFd_ && surfaceBuffer->GetVirAddr()) {
        std::fwrite(reinterpret_cast<const char*>(surfaceBuffer->GetVirAddr()),
                    surfaceBuffer->GetSize(), 1, dumpFd_);
    }
#endif
    if (needConvFormat_ || ((surfaceBuffer->GetWidth() != width_) || (surfaceBuffer->GetHeight() != height_))) {
        MEDIA_LOG_E("WH[" PUBLIC_LOG_U32 "," PUBLIC_LOG_U32 "] change to WH[" PUBLIC_LOG_U32 "," PUBLIC_LOG_U32 "]",
                    width_, height_, surfaceBuffer->GetWidth(), surfaceBuffer->GetHeight());
        needConvFormat_ = true;
    }
    MEDIA_LOG_E("needConvFormat_[" PUBLIC_LOG_D32 "]", static_cast<int32_t>(needConvFormat_));
    if (needConvFormat_ && !scale_) {
        scale_ = std::make_shared<Ffmpeg::Scale>();
        Ffmpeg::ScalePara scalePara {
                static_cast<int32_t>(width_),
                static_cast<int32_t>(height_),
                srcPixelFormat_,
                static_cast<int32_t>(width_),
                static_cast<int32_t>(height_),
                dstPixelFormat_,
        };
        FALSE_RETURN_V_MSG(scale_->Init(scalePara, srcData_, srcLineSize_,
                                        dstData_, dstLineSize_) == Status::OK, Status::ERROR_UNKNOWN, "Scale init error");
        for (auto i = 0; srcLineSize_[i] > 0; i++) {
            MEDIA_LOG_E("srcLineSize_[" PUBLIC_LOG_D32 "]:[" PUBLIC_LOG_D32 "]", i, srcLineSize_[i]);
        }
        for (auto i = 0; dstLineSize_[i] > 0; i++) {
            MEDIA_LOG_E("dstLineSize_[" PUBLIC_LOG_D32 "]:[" PUBLIC_LOG_D32 "]", i, dstLineSize_[i]);
        }
    }
    if (scale_) {
        auto bufferMem = inputInfo->GetMemory();
        auto ptr = bufferMem->GetReadOnlyData();
        srcData_[0] = const_cast<uint8_t*>(ptr);
        auto stride = surfaceMemory->GetSurfaceBufferStride();
        MEDIA_LOG_E("stride[" PUBLIC_LOG_U32 "]", stride);
        if (IsFormatYUV()) {
            GetYUVData(srcData_);
            scale_->Convert(srcData_, srcLineSize_, dstData_, dstLineSize_);
            surfaceMemory->Reset();
            ftruncate(surfaceBuffer->GetBufferHandle()->fd, 0);
            surfaceMemory->Write(dstData_[0], dstLineSize_[0] * height_, 0);
            surfaceBuffer->GetBufferHandle()->width = width_;
            surfaceBuffer->GetBufferHandle()->height = height_;
            surfaceBuffer->GetBufferHandle()->stride = dstLineSize_[0] * height_;
            surfaceBuffer->GetBufferHandle()->size = memory->GetSize();
        } else if (IsFormatNV()) {
            GetNVData(srcData_);
            scale_->Convert(srcData_, srcLineSize_, dstData_, dstLineSize_);
            surfaceMemory->Reset();
            ftruncate(surfaceBuffer->GetBufferHandle()->fd, 0);
            surfaceMemory->Write(dstData_[0], dstLineSize_[0] * height_ * 4, 0);
            surfaceBuffer->GetBufferHandle()->width = width_;
            surfaceBuffer->GetBufferHandle()->height = height_;
            surfaceBuffer->GetBufferHandle()->stride = dstLineSize_[0] * height_ * 4;
            surfaceBuffer->GetBufferHandle()->size = memory->GetSize();
        } else {
            MEDIA_LOG_E("Unsupported pixel format");
        }
    }
    auto ret = UpdateSurfaceBuffer(surfaceBuffer, surfaceMemory->GetFlushFence());
    if (ret != Status::OK) {
        MEDIA_LOG_W("UpdateSurfaceBuffer fail: " PUBLIC_LOG_U32, ret);
    }
    // After surface buffer sending to surface, we need to clear sptr.
    // So that we can request again surface buffer on the same SurfaceMemory
    surfaceMemory->ReleaseSurfaceBuffer();
    MEDIA_LOG_D("SurfaceSink write success");
    return Status::OK;
}

Status SurfaceSinkPlugin::Flush()
{
    return Status::OK;
}

Status SurfaceSinkPlugin::GetLatency(uint64_t& nanoSec)
{
    nanoSec = 10; // 10 ns
    return Status::OK;
}
} // namespace VidSurfaceSinkPlugin
} // namespace Plugin
} // namespace Media
} // namespace OHOS

#endif