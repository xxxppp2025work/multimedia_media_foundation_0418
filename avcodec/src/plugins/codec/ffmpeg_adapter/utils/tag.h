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

#ifndef TAG_H
#define TAG_H


namespace OHOS {
namespace Media {

typedef __uint8_t uint8_t;
typedef __uint16_t uint16_t;
typedef __uint32_t uint32_t;
typedef __uint64_t uint64_t;

/**
 * @brief Tag is a key-value pair used to settings or transfer information.
 *
 * The "key" member：An uint32_t index, defined as an enumerated type.
 *   Tag Index consisting of the following fragments:
 *   - reserved field
 *   - vendor extensions
 *   - section (regular, audio, video ...)
 *   - addition index
 *
 *   layout:
 *          +----------+---------+--------+----------------+
 *          | reserved | section | vendor | addition index |
 *          +----------+---------+--------+----------------+
 *    bit:   31 ... 22  21 ... 16    15    14 ............ 0
 *
 * The "value" member: Different tag have different value types,
 *                     which is defined in the plug-in interface.
 *
 * @since 1.0
 * @version 1.0
 */
enum struct Tag : uint32_t {
    INVALID = 0,
    MIME = INVALID + 1, ///< std::string
    TRACK_ID,                         ///< uint32_t, track id
    REQUIRED_OUT_BUFFER_CNT,          ///< uint32_t, required buffer count of plugin; read only tag
    REQUIRED_OUT_BUFFER_SIZE,         ///< uint32_t, required buffer size of plugin; read only tag
    BUFFER_ALLOCATOR,                 ///< Allocator, allocator to alloc buffers
};

} //namespace MEDIA
} //namespace OHOS
#endif // TAG_H

