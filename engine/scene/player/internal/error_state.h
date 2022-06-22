/*
 * Copyright (c) 2022-2022 Huawei Device Co., Ltd.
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

#include <memory>

#include "foundation/log.h"
#include "osal/thread/mutex.h"
#include "pipeline/core/error_code.h"
#include "play_executor.h"
#include "state.h"

#ifndef HISTREAMER_ERROR_STATE_H
#define HISTREAMER_ERROR_STATE_H
namespace OHOS {
namespace Media {
class ErrorState : public State {
public:
    explicit ErrorState(StateId stateId, PlayExecutor &executor) : State(stateId, "ErrorState", executor) {}

    ~ErrorState() override = default;

    std::tuple<ErrorCode, Action> Enter(Intent) override
    {
        return {ErrorCode::SUCCESS, Action::ACTION_BUTT};
    }

    std::tuple<ErrorCode, Action> Stop() override
    {
        MEDIA_LOG_I("stop error state");
        auto ret = executor_.DoStop();
        Action action = ret == ErrorCode::SUCCESS ? Action::TRANS_TO_STOPPED : Action::ACTION_BUTT;
        return {ret, action};
    }
};
} // namespace Media
} // namespace OHOS
#endif //HISTREAMER_ERROR_STATE_H
