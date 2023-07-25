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

#include <gtest/gtest.h>
#include <plugins/sink/audio_server_sink/audio_server_sink_plugin.h>

#include "scene/player/standard/hiplayer_impl.h"
#include "pipeline/filters/common/plugin_settings.h"

#define UNIT_TEST 1
using namespace OHOS::Media::Plugin;
using namespace OHOS::Media::Pipeline;
using namespace OHOS::Media::Plugin::AuSrSinkPlugin;

namespace OHOS {
namespace Media {
namespace Test {

TEST(TestMeta, set_para_to_sink_plugins)
{
    uint32_t sampleRate = 30000;
    AudioServerSinkPlugin* plugin = new AudioServerSinkPlugin("fdsf");
    sampleRate = 30000;
    auto status = plugin->SetParameter(Tag::AUDIO_SAMPLE_RATE, sampleRate);
    ASSERT_EQ(status, Status::OK);
    uint32_t channel = 8;
    status = plugin->SetParameter(Tag::AUDIO_OUTPUT_CHANNELS, channel);
    ASSERT_EQ(status, Status::OK);
}

TEST(TestMeta, find_unavailable_plugins)
{
    Meta meta;
    std::string artist("abcd");
    meta.Set<Tag::MEDIA_TITLE>(artist);
    auto cap = MetaToCapability(meta);
    auto plugins = FindAvailablePlugins(*cap, Plugin::PluginType::AUDIO_DECODER);
    ASSERT_TRUE(plugins.size() == 0);
}

TEST(TestMeta, find_allowed_parameter_map)
{
    FilterType filterType = FilterType::NONE;
    PluginParaAllowedMap map = PluginParameterTable::FindAllowedParameterMap(filterType);
    ASSERT_TRUE(map.size() == 0);
    filterType = FilterType::AUDIO_DECODER;
    map = PluginParameterTable::FindAllowedParameterMap(filterType);
    ASSERT_TRUE(map.size() != 0);
}
} // namespace Test
} // namespace Media
} // namespace OHOS