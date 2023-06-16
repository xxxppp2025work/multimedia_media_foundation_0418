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

#ifndef HISTREAMER_PLUGIN_INTF_GENERIC_PLUGIN_H
#define HISTREAMER_PLUGIN_INTF_GENERIC_PLUGIN_H

#include "plugin/common/plugin_caps.h"
#include "plugin_base.h"
#include "plugin_definition.h"
#include "plugin_manager.h"

// TODO:
//  1. plugin_manager.h 需要移动到 include, 让外部可访问
//  2. 跨 so 之后，单实例对象会是不同的对象, 需要分析此现象是否对 Generic Plugin 方案造成影响, 如何解决.
//     filter factory也是单实例, 可能也有影响. 但终极解决办法，是 histreamer so 编译成 a。
//  3. 实现REGISTER_GENERIC_PLUGIN宏，最好和 plugin definition 宏合并，让定义 generic plugin 更简单.

namespace OHOS {
namespace Media {
namespace Plugin {

/**
* @brief Generic plugin definition.
* It can be used to represent any user defined plugin (T), which must derived from PluginBase.
*
* @since 1.0
* @version 1.0
*/
template <typename T>
struct GenericPluginDef : public PluginDefBase {
    CapabilitySet inCaps;                    ///< Plug-in input capability, For details, @see Capability.
    CapabilitySet outCaps;                   ///< Plug-in output capability, For details, @see Capability.
    PluginCreatorFunc<T> creator {nullptr};  ///< Generic plugin create function.
    GenericPluginDef()
    {
        pluginType = PluginType::GENERIC_PLUGIN; ///< Plugin type, MUST be GENERIC_PLUGIN.
    }
};

template <typename T>
class AutoRegisterPlugin {
public:
    explicit AutoRegisterPlugin(GenericPluginDef definition) {
        PluginManager::Instance().RegisterPlugin(definition);
    }

    ~AutoRegisterPlugin() = default;
};

// 选插件的逻辑全部用 name + Caps
AutoRegisterPlugin<AvTranInputPlugin> name_(GenericPluginDef{"name", creator,  version});

} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif