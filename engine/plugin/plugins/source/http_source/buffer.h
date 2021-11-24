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
 
#ifndef HISTREAMER_BUFFER_H
#define HISTREAMER_BUFFER_H
#include "foundation/osal/thread/scoped_lock.h"

namespace OHOS {
namespace Media {
namespace Plugin {
struct CQueue {
    int read;
    int write;
    int capability;
    int len;
    unsigned char *base;
};

class Buffer {
public:
    Buffer() noexcept;
    virtual ~Buffer();
    virtual unsigned char *RingbufferOpen(int &size);
    virtual void RingbufferClose();
    virtual bool RingbufferWrite(unsigned char *src, unsigned int dataSize);
    virtual bool RingbufferRead(unsigned char *dst, unsigned int wantReadSize, unsigned int &realReadSize);
    virtual bool RingbufferPeek(unsigned char *dst, unsigned int wantReadSize, unsigned int &realReadSize);
    virtual void RingbufferReset();
    virtual unsigned int GetAvailableReadSize();
    bool RingbufferDrop(unsigned int dataSize);
    unsigned int GetAvailableWriteSize();

private:
    unsigned char *MallocWithReduce(int &size, int rate);
    bool InitCQueue(CQueue &queue, unsigned int size, unsigned char *buf);
    bool IsEmptyCQueue(CQueue &queue);
    int LengthOfCQueue(CQueue &queue);
    int AvailableOfCQueue(CQueue &queue);
    int EnCQueue(CQueue &queue, unsigned char *buf, unsigned int len);
    int DeCQueue(CQueue &queue, unsigned char *buf, unsigned int len);
    int PeekCQueue(CQueue &queue, unsigned int lenWant, unsigned char **buf1, unsigned int &len1, unsigned char **buf2, unsigned int &len2);
    void ResetCQueue(CQueue &queue);
    int capability_ {0};
    unsigned char *addr_ {nullptr};
    mutable OSAL::Mutex bufferMutex_ {};
    CQueue cQueue_ {0, 0, 0, 0, nullptr};
};
}
}
}

#endif