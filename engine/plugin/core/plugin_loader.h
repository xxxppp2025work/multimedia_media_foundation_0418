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

#ifndef HISTREAMER_PLUGIN_LOADER_H
#define HISTREAMER_PLUGIN_LOADER_H

#include <functional>
#include "interface/plugin_base.h"
#include "interface/plugin_definition.h"

namespace OHOS {
namespace Media {
namespace Plugin {
class PluginLoader {
public:
    PluginLoader(const PluginLoader &) = delete;

    PluginLoader operator=(const PluginLoader &) = delete;

    ~PluginLoader();

    static std::shared_ptr<PluginLoader> Create(const std::string &name, const std::string &path);

    std::function<Plugin::Status(std::shared_ptr<Register>)> FetchRegisterFunction();

    std::function<void()> FetchUnregisterFunction();

private:
    PluginLoader(void* handler, std::string name); // NOLINT: void*

    static void* LoadPluginFile(const std::string &path);

    static std::shared_ptr<PluginLoader> CheckSymbol(void* handler, const std::string &name); // NOLINT: void*

    static std::shared_ptr<PluginLoader> CheckCodecSymbol(void* handler, const std::string &name); // NOLINT: void*

    void UnLoadPluginFile();

private:
    const void *handler_;
    const std::string name_;
    std::function<Plugin::Status(std::shared_ptr<Register>)> registerFunc_ {nullptr};
    std::function<void(void)> unregisterFunc_ {nullptr};
};
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_LOADER_H
