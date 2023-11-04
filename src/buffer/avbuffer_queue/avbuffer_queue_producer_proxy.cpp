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

#include "buffer/avbuffer_queue_producer_proxy.h"
#include "buffer/avbuffer/include/avbuffer_utils.h"
#include "common/log.h"

namespace OHOS {
namespace Media {

#define ABQ_IPC_DEFINE_VARIABLES                            \
    MessageParcel arguments;                                \
    MessageParcel reply;                                    \
    MessageOption option;                                   \
    if (!arguments.WriteInterfaceToken(GetDescriptor())) {  \
        MEDIA_LOG_E("write interface token failed");        \
        return Status::ERROR_IPC_WRITE_INTERFACE_TOKEN;     \
    }

#define ABQ_IPC_SEND_REQUEST(command)                                          \
    do {                                                                       \
        auto ret = Remote()->SendRequest(command, arguments, reply, option);   \
        if (ret != 0) {                                                        \
            MEDIA_LOG_E("SendRequest return %d", ret);                         \
            return Status::ERROR_IPC_SEND_REQUEST;                             \
        }                                                                      \
        auto replyRet = static_cast<Status>(reply.ReadInt32());                \
        if (replyRet != Status::OK) {                                          \
            MEDIA_LOG_E("Remote return failed %d", ret);                       \
            return replyRet;                                                   \
        }                                                                      \
    } while (0)


class AVBufferQueueProducerProxyImpl: public AVBufferQueueProducerProxy {
public:
    explicit AVBufferQueueProducerProxyImpl(const sptr<IRemoteObject>& object):
            AVBufferQueueProducerProxy(object) { }
    ~AVBufferQueueProducerProxyImpl() override = default;
    AVBufferQueueProducerProxyImpl(const AVBufferQueueProducerProxyImpl&) = delete;
    AVBufferQueueProducerProxyImpl operator=(const AVBufferQueueProducerProxyImpl&) = delete;

    Status RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                          const AVBufferConfig& config, int32_t timeoutMs) override;
    Status PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override;
    Status ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available) override;

    Status AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled) override;
    Status DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer) override;

    Status SetBufferFilledListener(sptr<IBrokerListener>& listener) override;
    Status SetBufferAvailableListener(sptr<IProducerListener>& listener) override;

private:
    static inline BrokerDelegator<AVBufferQueueProducerProxyImpl> delegator_;
};

std::shared_ptr<AVBufferQueueProducerProxy> AVBufferQueueProducerProxy::Create(const sptr<IRemoteObject>& object)
{
    return std::make_shared<AVBufferQueueProducerProxyImpl>(object);
}

AVBufferQueueProducerProxy::AVBufferQueueProducerProxy(const sptr<IRemoteObject>& object):
        IRemoteProxy<AVBufferQueueProducerInterface>(object) { }

Status AVBufferQueueProducerProxyImpl::RequestBuffer(std::shared_ptr<AVBuffer>& outBuffer,
                      const AVBufferConfig& config, int32_t timeoutMs)
{
    ABQ_IPC_DEFINE_VARIABLES

    MarshallingConfig(arguments, config);

    ABQ_IPC_SEND_REQUEST(PRODUCER_REQUEST_BUFFER);

    outBuffer = AVBuffer::CreateAVBuffer(reply);
    if (outBuffer == nullptr) {
        MEDIA_LOG_E("CreateAVBuffer failed");
        return Status::ERROR_CREATE_BUFFER;
    }

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::PushBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available)
{
    ABQ_IPC_DEFINE_VARIABLES

    if (inBuffer == nullptr) {
        MEDIA_LOG_E("inBuffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    arguments.WriteUint64(inBuffer->GetUniqueId());
    arguments.WriteBool(available);

    ABQ_IPC_SEND_REQUEST(PRODUCER_PUSH_BUFFER);

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::ReturnBuffer(const std::shared_ptr<AVBuffer>& inBuffer, bool available)
{
    ABQ_IPC_DEFINE_VARIABLES

    if (inBuffer == nullptr) {
        MEDIA_LOG_E("inBuffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    arguments.WriteUint64(inBuffer->GetUniqueId());
    arguments.WriteBool(available);

    ABQ_IPC_SEND_REQUEST(PRODUCER_RETURN_BUFFER);

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::AttachBuffer(std::shared_ptr<AVBuffer>& inBuffer, bool isFilled)
{
    ABQ_IPC_DEFINE_VARIABLES

    if (inBuffer == nullptr) {
        MEDIA_LOG_E("inBuffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    inBuffer->WriteToMessageParcel(arguments);
    arguments.WriteBool(isFilled);

    ABQ_IPC_SEND_REQUEST(PRODUCER_ATTACH_BUFFER);

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::DetachBuffer(const std::shared_ptr<AVBuffer>& outBuffer)
{
    ABQ_IPC_DEFINE_VARIABLES

    if (outBuffer == nullptr) {
        MEDIA_LOG_E("inBuffer is null");
        return Status::ERROR_NULL_POINT_BUFFER;
    }

    arguments.WriteUint64(outBuffer->GetUniqueId());

    ABQ_IPC_SEND_REQUEST(PRODUCER_DETACH_BUFFER);

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::SetBufferFilledListener(sptr<IBrokerListener>& listener)
{
    ABQ_IPC_DEFINE_VARIABLES

    arguments.WriteRemoteObject(listener->AsObject());

    ABQ_IPC_SEND_REQUEST(PRODUCER_SET_FILLED_LISTENER);

    return Status::OK;
}

Status AVBufferQueueProducerProxyImpl::SetBufferAvailableListener(sptr<IProducerListener>& listener)
{
    ABQ_IPC_DEFINE_VARIABLES

    arguments.WriteRemoteObject(listener->AsObject());

    ABQ_IPC_SEND_REQUEST(PRODUCER_SET_AVAILABLE_LISTENER);

    return Status::OK;
}

} // namespace Media
} // namespace OHOS