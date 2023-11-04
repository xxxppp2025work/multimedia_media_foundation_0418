//
// Created by Administrator on 2023/10/27.
//

#ifndef HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_INTERFACE_H
#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_INTERFACE_H

#include "iremote_broker.h"
#include "buffer/avbuffer_queue_define.h"

namespace OHOS {
namespace Media {

class AVBufferQueueProducerInterface: public IRemoteBroker {
public:
    virtual Status RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                                  const AVBufferConfig& config, int32_t timeoutMs) = 0;
    virtual Status PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) = 0;
    virtual Status ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) = 0;

    virtual Status AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled) = 0;
    virtual Status DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) = 0;

    virtual Status SetBufferFilledListener(sptr<IBrokerListener>& listener) = 0;
    virtual Status SetBufferAvailableListener(sptr<IProducerListener>& listener) = 0;

    DECLARE_INTERFACE_DESCRIPTOR(u"Media.AVBufferQueueProducerInterface");

protected:
    enum {
        PRODUCER_REQUEST_BUFFER = 0,
        PRODUCER_PUSH_BUFFER = 1,
        PRODUCER_RETURN_BUFFER = 2,
        PRODUCER_ATTACH_BUFFER = 3,
        PRODUCER_DETACH_BUFFER = 4,
        PRODUCER_SET_FILLED_LISTENER = 5,
        PRODUCER_SET_AVAILABLE_LISTENER = 6
    };
};

} // namespace Media
} // namespace OHOS


#endif //#define HISTREAMER_FOUNDATION_AVBUFFER_QUEUE_PRODUCER_INTERFACE_H

