#include "./include/avbuffer_queue_impl.h"
#include "common/log.h"

namespace OHOS {
namespace Media {

std::shared_ptr<AVBufferQueue> AVBufferQueue::CreateSurfaceWrapper(
        sptr<OHOS::Surface> &surface, const std::string &name)
{
    return std::make_shared<AVBufferQueueSurfaceWrapper>(surface, name);
}

AVBufferQueueSurfaceWrapper::AVBufferQueueSurfaceWrapper(sptr<Surface>& surface, const std::string& name):
        AVBufferQueueImpl(0, MemoryType::UNKNOWN_MEMORY, surface, name)
{
}

sptr<Surface> AVBufferQueueSurfaceWrapper::GetSurface()
{
    return surface_;
}

}
}