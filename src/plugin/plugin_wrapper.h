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

#ifndef HISTREAMER_PLUGIN_WRAPPER_H
#define HISTREAMER_PLUGIN_WRAPPER_H

#include "pre_defines.h"
#include <stdint.h>
#include "inner_api/common/status.h"
#include "inner_api/meta/meta_key.h"
#include "plugin/plugin_info.h"

namespace OHOS {
namespace Media {
namespace Plugin {
struct DataSourceWrapper : DataSource {
    DataSourceWrapper(uint32_t pkgVersion, std::shared_ptr<DataSourceHelper> dataSource);
    ~DataSourceWrapper() override = default;

    Status ReadAt(int64_t offset, std::shared_ptr<AVBuffer>& buffer, size_t expectedLen) override;
    Status GetSize(uint64_t& size) override;
    Seekable GetSeekable() override;
private:
    MEDIA_UNUSED uint32_t version;
    std::shared_ptr<DataSourceHelper> helper;
};

void ConvertToMediaInfoHelper(uint32_t pkgVersion, const MediaInfo& src, MediaInfoHelper& dest);
} // namespace Plugin
} // namespace Media
} // namespace OHOS
#endif // HISTREAMER_PLUGIN_WRAPPER_H
