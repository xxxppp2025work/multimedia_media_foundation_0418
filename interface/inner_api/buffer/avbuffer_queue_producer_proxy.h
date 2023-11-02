//
// Created by Administrator on 2023/10/27.
//

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_PROXY_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_PROXY_H

#include "buffer/avbuffer_queue_producer_interface.h"
#include "iremote_proxy.h"

namespace OHOS {
namespace Media {

class AVBufferQueueProducerProxy: public IRemoteProxy<AVBufferQueueProducerInterface> {
public:
    static std::shared_ptr<AVBufferQueueProducerProxy> Create(const sptr<IRemoteObject>& object);

    ~AVBufferQueueProducerProxy() override = default;
    AVBufferQueueProducerProxy(const AVBufferQueueProducerProxy&) = delete;

    Status RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                                  const AVBufferConfig& config, int32_t timeoutMs) override = 0;
    Status PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool cancel) override = 0;
    Status ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool cancel) override = 0;

    Status AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled) override = 0;
    Status DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) override = 0;

    Status SetBufferFilledListener(sptr<IBrokerListener>& listener) override = 0;
    Status SetBufferAvailableListener(sptr<IProducerListener>& listener) override = 0;

protected:
    explicit AVBufferQueueProducerProxy(const sptr<IRemoteObject>& object);
};

}
}

#endif //HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_PROXY_H
