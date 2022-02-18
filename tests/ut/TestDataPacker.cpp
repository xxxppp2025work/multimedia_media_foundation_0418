//
// Created by cst on 2022/2/17.
//

#include "gtest/gtest.h"
#include "common/any.h"
#define private public
#define protected public
#define UNIT_TEST 1

#include "../engine/pipeline/filters/demux/data_packer.h"
#include "type_define.h"
#include "plugin/common/plugin_buffer.h"
#include "fstream"


namespace OHOS::Media::Test {
class DataPackerTest: public :: testing::Test {
public:
    std::shared_ptr<DataPacker> dataPacker;
    std::shared_ptr<DataPacker> dataPacker1;
    void SetUp() override
    {
        dataPacker = std::make_shared<DataPacker>();
        dataPacker1 = std::make_shared<DataPacker>();
    }

    void TearDown() override
    {
    }
};

    std::shared_ptr<Plugin::Buffer> CreateOneNewBuffer()
    {
        auto bufferPtr=std::make_shared<Plugin::Buffer>();
        if(bufferPtr) {
            uint8_t data[5000];
            std::uninitialized_fill_n(data,4096,1);
            auto memory = bufferPtr->AllocMemory(nullptr ,4096);
            memory->Write(data,4096);
            return bufferPtr;
        }
    }

    //这个函数逻辑不对
    void DataPackerPublicInterfaceTest(std::shared_ptr<DataPacker> dataPacker,
                                       std::shared_ptr<Plugin::Buffer> bufferPtr, uint32_t offset, uint32_t size, uint64_t& curOffset)
    {
        push: dataPacker->PushData(bufferPtr, offset);
        bool tmp = dataPacker->IsDataAvailable(offset, size, curOffset);
        if(tmp) {
            dataPacker->PeekRange(offset, size, bufferPtr);
            dataPacker->GetRange(offset, size, bufferPtr);
        }
        else {
            offset = curOffset;
            goto push;
        }
    }

    //offset == bufOffset 0 buffer is enough    TestResult:true
#if 0
    TEST_F(DataPackerTest, 1)
    {
        ASSERT_FALSE(dataPacker == nullptr);
        auto bufferPtr = CreateOneNewBuffer();
        ASSERT_FALSE(bufferPtr == nullptr);
        uint64_t curOffset = 0;
        DataPackerPublicInterfaceTest(dataPacker, bufferPtr, 0, 4096, curOffset);
    }
#else
    //offset == bufOffset but 0 buffer is not enough
    TEST_F(DataPackerTest, 2)
    {
        ASSERT_FALSE(dataPacker1 == nullptr);
        auto bufferPtr = CreateOneNewBuffer();
        ASSERT_FALSE(bufferPtr == nullptr);
        uint64_t curOffset = 0;
        DataPackerPublicInterfaceTest(dataPacker, bufferPtr, 0, 5000, curOffset);
    }
#endif
}