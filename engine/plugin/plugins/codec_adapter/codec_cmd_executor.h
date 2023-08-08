/*
 * Copyright (c) 2023-2023 Huawei Device Co., Ltd.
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

#if defined(VIDEO_SUPPORT)

#ifndef HISTREAMER_PLUGIN_CODEC_CMD_EXECUTOR_H
#define HISTREAMER_PLUGIN_CODEC_CMD_EXECUTOR_H
#include <map>
#include <vector>
#include "foundation/osal/thread/condition_variable.h"
#include "foundation/osal/thread/mutex.h"
#include "plugin/common/any.h"
#include "plugin/common/plugin_types.h"
#include "plugin/interface/plugin_base.h"
#include "v1_0/codec_types.h"
#include "v1_0/icodec_component.h"

namespace OHOS {
namespace Media {
namespace Plugin {
namespace CodecAdapter {
using namespace OHOS::HDI::Codec::V1_0;
enum Result {
    INVALID,
    SUCCESS,
    FAIL
};
class CodecCmdExecutor {
public:
    CodecCmdExecutor(sptr<ICodecComponent>& component, uint32_t inPortIndex);
    ~CodecCmdExecutor() = default;

    Status OnEvent(CodecEventType event, const EventInfo& info);
    Status SendCmd(CodecCommandType cmd, const Plugin::Any& param);
    bool WaitCmdResult(CodecCommandType cmd, const Plugin::Any& param);
    Status SetCallback(Callback* cb);
private:
    void HandleEventCmdComplete(uint32_t data1, uint32_t data2);
    void HandleEventPortSettingsChanged(uint32_t  data1, uint32_t data2);
    void HandleEventBufferFlag(uint32_t data1, uint32_t data2);
    void HandleEventError(uint32_t data1, uint32_t data2);

    Callback* callback_ {nullptr};

    sptr<ICodecComponent> codecComp_{nullptr};
    uint32_t inPortIndex_;
    OSAL::Mutex mutex_;
    OSAL::ConditionVariable cond_;

    int lastCmd_ = -2; // -1 for error cmd and -2 for invaild
    std::map<CodecCommandType, Any> resultMap_{};
};
} // namespace CodecAdapter
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_CODEC_CMD_EXECUTOR_H
#endif