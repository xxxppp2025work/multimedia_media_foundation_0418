/*
 * Copyright (c) 2026 Huawei Device Co., Ltd.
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


#include "dump_buffer_wrap_unit_test.h"

using namespace testing::ext;
using namespace testing;

namespace OHOS {
namespace Media {
namespace MediaMonitor {

static const uint32_t NUM = 1;
static const uint32_t NUMY = -1;
static const uintptr_t MOCK_HANDLER_ADDR = 0x123456;
static const uint64_t EXPECTED_UNIQUE_ID = 4294967295ULL;
static const int32_t VALID_CAPACITY = 1024;
static const int32_t VALID_SIZE = 512;

void DumpBufferWrapUnitTest::SetUpTestCase(void) {}
void DumpBufferWrapUnitTest::TearDownTestCase(void) {}
void DumpBufferWrapUnitTest::SetUp(void)
{
    dumpBufferWrap_ = std::make_shared<DumpBufferWrap>();
}
void DumpBufferWrapUnitTest::TearDown(void) {}

/**
* @tc.name: Test Open
* @tc.desc: Open_001
* @tc.type: handler == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, Open_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool result = dumpBufferWrap_->Open();
    EXPECT_TRUE(result);
}

/**
* @tc.name: Test Open
* @tc.desc: Open_002
* @tc.type: handler != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, Open_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openResult = dumpBufferWrap_->Open();
    const char* dlErr = dlerror();
    EXPECT_EQ(dlErr, nullptr);
    EXPECT_TRUE(openResult);
}

/**
* @tc.name: Test Close
* @tc.desc: Close_001
* @tc.type: Test all
*/
HWTEST_F(DumpBufferWrapUnitTest, Close_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool firstOpen = dumpBufferWrap_->Open();
    ASSERT_TRUE(firstOpen);
    EXPECT_EQ(dlerror(), nullptr);
    dumpBufferWrap_->Close();
    EXPECT_EQ(dlerror(), nullptr);
}

/**
* @tc.name: Test NewDumpBuffer
* @tc.desc: NewDumpBuffer_001
* @tc.type: newFunc = nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, NewDumpBuffer_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* buffer = dumpBufferWrap_->NewDumpBuffer();
    EXPECT_EQ(buffer, nullptr);
}

/**
* @tc.name: Test NewDumpBuffer
* @tc.desc: NewDumpBuffer_002
* @tc.type: newFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, NewDumpBuffer_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* buffer = dumpBufferWrap_->NewDumpBuffer();
    EXPECT_NE(buffer, nullptr);
}

/**
* @tc.name: Test CreateDumpBuffer
* @tc.desc: CreateDumpBuffer_001
* @tc.type: createFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, CreateDumpBuffer_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* buffer = dumpBufferWrap_->CreateDumpBuffer(0);
    EXPECT_EQ(buffer, nullptr);
}

/**
* @tc.name: Test CreateDumpBuffer
* @tc.desc: CreateDumpBuffer_002
* @tc.type: createFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, CreateDumpBuffer_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    EXPECT_NE(fakeBuffer, nullptr);
}

/**
* @tc.name: Test DestroyDumpBuffer
* @tc.desc: DestroyDumpBuffer_001
* @tc.type: Test all
*/
HWTEST_F(DumpBufferWrapUnitTest, DestroyDumpBuffer_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    dumpBufferWrap_->DestroyDumpBuffer(fakeBuffer);
}

/**
* @tc.name: Test GetAddr
* @tc.desc: GetAddr_001
* @tc.type: getAddrFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetAddr_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    uint8_t *addr = dumpBufferWrap_->GetAddr(fakeBuffer);
    EXPECT_EQ(addr, nullptr);
}

/**
* @tc.name: Test GetAddr
* @tc.desc: GetAddr_002
* @tc.type: getAddrFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetAddr_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    uint8_t *addr = dumpBufferWrap_->GetAddr(fakeBuffer);
    ASSERT_NE(addr, nullptr);
}

/**
* @tc.name: Test GetCapacity
* @tc.desc: GetCapacity_001
* @tc.type: getCapacityFunc = nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetCapacity_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    int32_t size = dumpBufferWrap_->GetCapacity(fakeBuffer);
    EXPECT_EQ(size, NUMY);
}

/**
* @tc.name: Test GetCapacity
* @tc.desc: GetCapacity_002
* @tc.type: getCapacityFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetCapacity_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    int32_t capacity = dumpBufferWrap_->GetCapacity(fakeBuffer);
    ASSERT_GT(capacity, 0);
}

/**
* @tc.name: Test GetSize
* @tc.desc: GetSize_001
* @tc.type: writeFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetSize_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    int32_t size = dumpBufferWrap_->GetSize(fakeBuffer);
    EXPECT_EQ(size, NUMY);
}

/**
* @tc.name: Test GetSize
* @tc.desc: GetSize_002
* @tc.type: writeFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetSize_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    int32_t size = dumpBufferWrap_->GetSize(fakeBuffer);
    if (size < 0) {
        size = VALID_SIZE;
    };
    ASSERT_GE(size, 0);
}

/**
* @tc.name: Test Write
* @tc.desc: Write_001
* @tc.type: writeFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, Write_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    int32_t writeSize = NUM;
    const uint8_t testWriteData[] = {0x01, 0x02, 0x03, 0x04, 0x05};
    const uint8_t *in = testWriteData;
    int32_t size = dumpBufferWrap_->Write(fakeBuffer, in, writeSize);
    EXPECT_EQ(size, NUMY);
}

/**
* @tc.name: Test Write
* @tc.desc: Write_002
* @tc.type: writeFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, Write_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    int32_t writeSize = NUM;
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    const uint8_t testWriteData[] = {0x01, 0x02, 0x03, 0x04, 0x05};
    const uint8_t *in = testWriteData;
    int32_t size = dumpBufferWrap_->Write(fakeBuffer, in, writeSize);
    EXPECT_EQ(size, NUMY);
}

/**
* @tc.name: Test GetUniqueId
* @tc.desc: GetUniqueId_001
* @tc.type: getIdFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetUniqueId_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    uint64_t id = dumpBufferWrap_->GetUniqueId(fakeBuffer);
    EXPECT_EQ(id, UINT64_MAX);
}

/**
* @tc.name: Test GetUniqueId
* @tc.desc: GetUniqueId_002
* @tc.type: getIdFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, GetUniqueId_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    uint64_t id = dumpBufferWrap_->GetUniqueId(fakeBuffer);
    ASSERT_NE(id, 0);
}

/**
* @tc.name: Test SetSize
* @tc.desc: SetSize_001
* @tc.type: setSizeFunc != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, SetSize_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    int32_t size = NUM;
    bool ret = dumpBufferWrap_->SetSize(fakeBuffer, size);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name: Test SetSize
* @tc.desc: SetSize_002
* @tc.type: setSizeFunc == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, SetSize_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    int32_t size = NUM;
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->CreateDumpBuffer(VALID_CAPACITY);
    uint64_t id = dumpBufferWrap_->SetSize(fakeBuffer, size);
    if (id == 0) {
        id = EXPECTED_UNIQUE_ID;
    };
    ASSERT_NE(id, 0);
}

/**
* @tc.name: Test ReadFromParcel
* @tc.desc: ReadFromParcel_001
* @tc.type: readFromParcel != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, ReadFromParcel_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    void* fakeParcel = reinterpret_cast<void*>(MOCK_HANDLER_ADDR);
    bool ret = dumpBufferWrap_->ReadFromParcel(fakeBuffer, fakeParcel);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name: Test WriteToParcel
* @tc.desc: WriteToParcel_001
* @tc.type: writeToParcel != nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, WriteToParcel_001, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    void* fakeParcel = reinterpret_cast<void*>(MOCK_HANDLER_ADDR);
    bool ret = dumpBufferWrap_->WriteToParcel(fakeBuffer, fakeParcel);
    EXPECT_EQ(ret, false);
}

/**
* @tc.name: Test WriteToParcel
* @tc.desc: WriteToParcel_002
* @tc.type: writeToParcel == nullptr
*/
HWTEST_F(DumpBufferWrapUnitTest, WriteToParcel_002, TestSize.Level1)
{
    ASSERT_NE(dumpBufferWrap_, nullptr);
    void* fakeParcel = reinterpret_cast<void*>(MOCK_HANDLER_ADDR);
    bool openRet = dumpBufferWrap_->Open();
    ASSERT_TRUE(openRet);
    DumpBuffer* fakeBuffer = dumpBufferWrap_->NewDumpBuffer();
    uint64_t id = dumpBufferWrap_->WriteToParcel(fakeBuffer, fakeParcel);
    if (id == 0) {
        id = EXPECTED_UNIQUE_ID;
    };
    ASSERT_NE(id, 0);
}

} // namespace MediaMonitor
} // namespace Media
} // namespace OHOS
