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
 
#include "buffer.h"
#include "foundation/log.h"
#include <securec.h>
#include <algorithm>

namespace OHOS {
namespace Media {
namespace Plugin {
constexpr int BUFFER_MIN_SIZE = 150 * 1024;
Buffer::Buffer() noexcept {}
Buffer::~Buffer() {}
unsigned char *Buffer::RingbufferOpen(int &size)
{
    addr_ = MallocWithReduce(size, 80);
    if (addr_ == nullptr) {
        capability_ = 0;
        return nullptr;
    }
    capability_ = size;
    memset_s(addr_, size, 0, size);
    return (InitCQueue(cQueue_, size, addr_) == true) ? addr_ : nullptr;
}

void Buffer::RingbufferClose()
{
    if (addr_ != nullptr) {
        free(addr_);
        addr_ = nullptr;
        capability_ = 0;
    }
}

bool Buffer::RingbufferWrite(unsigned char *src, unsigned int dataSize)
{
    if (addr_ == nullptr) {
        return false;
    }
    {
        OSAL::ScopedLock lock(bufferMutex_);
        int ret = EnCQueue(cQueue_, src, dataSize);
        return (ret == 0);
    }

}

bool Buffer::RingbufferRead(unsigned char *dst, unsigned int wantReadSize, unsigned int &realReadSize)
{
    if (dst == nullptr) {
        return false;
    }
    {
        OSAL::ScopedLock lock(bufferMutex_);
        unsigned char *buf1 = nullptr;
        unsigned char *buf2 = nullptr;
        unsigned int len1 = 0;
        unsigned int len2 = 0;
        PeekCQueue(cQueue_, wantReadSize, &buf1, len1, &buf2, len2);
        if (wantReadSize == (len1 + len2)) {
            memcpy(dst, buf1, len1);
            memcpy(dst + len1, buf2, len2);
            DeCQueue(cQueue_, nullptr, wantReadSize);
            realReadSize = wantReadSize;
            return true;
        }
        memset_s(dst, wantReadSize, 0x00, wantReadSize);
        realReadSize = 0;
    }
    return false;
}

bool Buffer::RingbufferPeek(unsigned char *dst, unsigned int wantReadSize, unsigned int &realReadSize)
{
    if (dst == nullptr) {
        return false;
    }
    {
        OSAL::ScopedLock lock(bufferMutex_);
        unsigned char *buf1 = nullptr;
        unsigned char *buf2 = nullptr;
        unsigned int len1 = 0;
        unsigned int len2 = 0;
        PeekCQueue(cQueue_, wantReadSize, &buf1, len1, &buf2, len2);
        if (wantReadSize == (len1 + len2)) {
            memcpy(dst, buf1, len1);
            memcpy(dst + len1, buf2, len2);
            realReadSize = wantReadSize;
            return true;
        }
        memset_s(dst, wantReadSize, 0x00, wantReadSize);
        realReadSize = 0;
    }
    return false;
}

bool Buffer::RingbufferDrop(unsigned int dataSize)
{
	{
        OSAL::ScopedLock lock(bufferMutex_);
        unsigned char *buf1 = nullptr;
        unsigned char *buf2 = nullptr;
        unsigned int len1 = 0;
        unsigned int len2 = 0;
        PeekCQueue(cQueue_, dataSize, &buf1, len1, &buf2, len2);
        if (dataSize == len1 + len2) {
            DeCQueue(cQueue_, nullptr, dataSize);
            return true;
        }
        return false;
	}
}

unsigned int Buffer::GetAvailableWriteSize()
{
    {
        OSAL::ScopedLock lock(bufferMutex_);
        int ret = LengthOfCQueue(cQueue_);
        return ret;
    }
}

void Buffer::RingbufferReset()
{
    {
        OSAL::ScopedLock lock(bufferMutex_);
        ResetCQueue(cQueue_);
        if (addr_ != nullptr) {
            memset_s(addr_, capability_, 0, capability_);
        }
    }
}

unsigned int Buffer::GetAvailableReadSize()
{
    {
        OSAL::ScopedLock lock(bufferMutex_);
        int ret = AvailableOfCQueue(cQueue_);
        return ret;
    }
}

unsigned char *Buffer::MallocWithReduce(int &size, int rate)
{
    if (size <= 0) {
        MEDIA_LOG_E("alloc %d failed", size);
        return nullptr;
    }
    int mallocSize = size;
    unsigned char *ptr = (unsigned char *)malloc(mallocSize);
    if (ptr != nullptr) {
        MEDIA_LOG_I("malloc %d success", mallocSize);
        return ptr;
    }

    while (mallocSize > BUFFER_MIN_SIZE) {
        int nextMallocSize = mallocSize * rate / 100;
        mallocSize = std::min(nextMallocSize, BUFFER_MIN_SIZE);
        ptr = (unsigned char *)malloc(mallocSize);
        if (ptr != nullptr) {
            MEDIA_LOG_I("malloc %d success", mallocSize);
            size = mallocSize;
            return ptr;
        }
    }
    return nullptr;
}

bool Buffer::InitCQueue(CQueue &queue, unsigned int size, unsigned char *buf)
{
    if (buf == nullptr) {
        return false;
    }
    queue.capability = size;
    queue.base = buf;
    queue.len = 0;
    queue.read = 0;
    queue.write = 0;
    return true;
}

bool Buffer::IsEmptyCQueue(CQueue &queue)
{
    return (queue.len == 0);
}

int Buffer::LengthOfCQueue(CQueue &queue)
{
    return queue.len;
}

int Buffer::AvailableOfCQueue(CQueue &queue)
{
    return (queue.capability - queue.len);
}

int Buffer::EnCQueue(CQueue &queue, unsigned char *buf, unsigned int len)
{
    if (AvailableOfCQueue(queue) < len) {
        return -1;
    }
    queue.len += len;
    int distanceToEnd = queue.capability - queue.write;
    if (distanceToEnd > len) {
        if (buf != nullptr) {
            memcpy((uint8_t *)&queue.base[queue.write], (uint8_t *)buf, len);
        }
        queue.write += len;
    } else {
        if (buf != nullptr) {
            memcpy((uint8_t *)&queue.base[queue.write], (uint8_t *)buf, distanceToEnd);
            memcpy((uint8_t *)&queue.base[0], (((uint8_t *)buf) + distanceToEnd), len - distanceToEnd);
        }
        queue.write = len - distanceToEnd;
    }
    return 0;
}

int Buffer::DeCQueue(CQueue &queue, unsigned char *buf, unsigned int len)
{
    if (LengthOfCQueue(queue) < len) {
        return -1;
    }
    queue.len -= len;

    if (buf != nullptr) {
        int distanceToEnd = queue.capability - queue.read;
        if (distanceToEnd > len) {
            if (buf != nullptr) {
                memcpy((uint8_t *)buf, (uint8_t *)&queue.base[queue.read], len);
                queue.read += len;
            } else {
                if (buf != nullptr) {
                    memcpy((uint8_t *)buf, (uint8_t *)&queue.base[queue.read], distanceToEnd);
                    memcpy((((uint8_t *)buf) + distanceToEnd), (uint8_t *)&queue.base[0], len - distanceToEnd);
                    queue.read = len - distanceToEnd;
                }
            }
        }
    } else {
        queue.read = (queue.capability > 0) ? (queue.read + len) % queue.capability : 0;
    }
    return 0;
}

int Buffer::PeekCQueue(CQueue &queue, unsigned int wantLength, unsigned char **buf1, unsigned int &len1, unsigned char **buf2, unsigned int &len2)
{
    if (LengthOfCQueue(queue) < wantLength) {
        return -1;
    }
    *buf1 = &(queue.base[queue.read]);
    if ((queue.write > queue.read) || (queue.capability - queue.read >= wantLength)) {
        len1 = wantLength;
        *buf2 = nullptr;
        len2 = 0;
        return 0;
    } else {
        len1 = queue.capability - queue.read;
        buf2 = &(queue.base[0]);
        len2 = wantLength - len1;
        return 0;
    }
}

void Buffer::ResetCQueue(CQueue &queue)
{
    queue.len = 0;
    queue.capability = 0;
    queue.read = 0;
    queue.write = 0;
    queue.base = nullptr;
}

}
}
}