# HiStreamer (multimedia_media_foundation_md) Agent Guidelines

## Build Commands

### GN Build System (Primary)
```bash
# Build the entire project
gn build

# Build specific component
gn build :media_foundation

# Build tests
gn build :histreamer_test
gn build :media_foundation_unit_test
```

### CMake Build System (Alternative)
```bash
# Configure and build
cmake -B build -S .
cmake --build build

# Build specific target
cmake --build build --target histreamer_tests
```

### Running Tests
```bash
# Run all unit tests
./histreamer_tests

# Run specific test suite (from tests/unittest)
./avbuffer_unit_test
./avbuffer_queue_unit_test
./filter_unit_test
./format_unit_test
./meta_unit_test
./osal_unit_test
./pipline_unit_test

# Run specific test using gtest filter
./histreamer_tests --gtest_filter=AVBufferInnerUnitTest.testAvbufferCreate001

# Run tests from test/unittest directory
./histreamer_test
```

## Code Style Guidelines

### File Headers
All source files must include the Apache 2.0 license header:
```cpp
/*
 * Copyright (c) 2023-2025 Huawei Device Co., Ltd.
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
```

### Include Guards
Use `#ifndef` style include guards with descriptive names:
```cpp
#ifndef HISTREAMER_PIPELINE_CORE_PIPELINE_H
#define HISTREAMER_PIPELINE_CORE_PIPELINE_H
// ...
#endif // HISTREAMER_PIPELINE_CORE_PIPELINE_H
```

### Namespaces
Use nested namespace structure for all code:
```cpp
namespace OHOS {
namespace Media {
namespace Pipeline {
// Code here
} // namespace Pipeline
} // namespace Media
} // namespace OHOS
```

### Imports and Includes
- System includes first: `#include <memory>`, `#include <string>`
- Project includes use quotes: `#include "plugin/plugin_base.h"`
- Use relative paths within the project
- Keep includes minimal and organized

### Naming Conventions
- **Classes**: PascalCase (e.g., `Pipeline`, `Filter`, `PluginBase`)
- **Functions**: PascalCase for public methods (e.g., `GetParameter`, `SetCallback`)
- **Variables**: camelCase with trailing underscore for members (e.g., `pluginName_`, `eventReceiver_`)
- **Constants**: UPPER_SNAKE_CASE (e.g., `HST_LOG_TAG`, `THREAD_PRIORITY_41`)
- **Enums**: PascalCase (e.g., `Status`, `ErrorType`)
- **Macros**: UPPER_SNAKE_CASE (e.g., `DECLARE_INFO_CLASS`)

### Type Usage
- Use `std::shared_ptr<T>` for shared ownership
- Use `std::unique_ptr<T>` for exclusive ownership
- Use `std::make_shared<T>()` and `std::make_unique<T>()` for creation
- Prefer `auto` when type is obvious from context
- Use `int32_t`, `uint32_t` for fixed-width integers

### Error Handling
- Use `Status` enum for return values (defined in `interface/inner_api/common/status.h`)
- Common statuses: `Status::OK`, `Status::ERROR_UNKNOWN`, `Status::ERROR_NO_MEMORY`
- Always check return values from plugin and pipeline operations
- Use `Status::ERROR_UNIMPLEMENTED` for unimplemented methods

### Memory Management
- RTTI is disabled (-fno-rtti), avoid `dynamic_cast`
- Exceptions are enabled (-fexceptions), use sparingly
- Use smart pointers exclusively, avoid raw pointers where possible
- Follow RAII principles for resource management

### Formatting
- Use 4-space indentation
- Opening braces on same line for functions/classes
- Opening braces on new line for namespaces
- Max line length: 120 characters
- Add space after commas, before opening braces in control structures

### Class Design
- Delete copy constructor and assignment operator for non-copyable classes:
  ```cpp
  HiPlayerImpl(const HiPlayerImpl& other) = delete;
  HiPlayerImpl& operator=(const HiPlayerImpl& other) = delete;
  ```
- Use `override` keyword for overridden virtual methods
- Make destructors `virtual` for polymorphic base classes
- Use `explicit` for single-argument constructors

### Plugin Architecture
- All plugins inherit from `PluginBase` (interface/inner_api/plugin/plugin_base.h)
- Implement required lifecycle methods: `Init()`, `Prepare()`, `Start()`, `Stop()`, `Reset()`, `Deinit()`
- Use `Status` enum for all plugin operations
- Implement `Callback` interface for event notification
- Register plugins through plugin manager

### Testing Guidelines
- Use gtest framework with `HWTEST` macro
- Test naming: `test<ClassName>_<Description>` (e.g., `testPluginBase_001`)
- Use `TestSize.Level1` for basic tests
- Include test metadata in comments:
  ```cpp
  /**
   * @tc.name: testPluginBase_001
   * @tc.desc: testPluginBase_001
   * @tc.type: FUNC
   */
  ```
- Use `SetUp()` and `TearDown()` for test initialization/cleanup
- Mock dependencies using mock classes

### Logging
- Define log tag at file start: `#define HST_LOG_TAG "Filter"`
- Use `MEDIA_LOGD`, `MEDIA_LOGI`, `MEDIA_LOGW`, `MEDIA_LOGE` macros
- Include context in log messages

### Compilation Flags
- Standard: C++17
- Optimization: `-O2`
- Position Independent Code: `-fPIC`
- Warnings: `-Wall`, `-Wno-unused-but-set-variable`, `-Wno-format`
- Features: `-fexceptions`, `-fno-rtti`

### Project Structure
- `interface/inner_api/`: Public interfaces and headers
- `src/`: Core implementation (buffer, meta, osal, pipeline, plugin, filter)
- `engine/`: Engine implementation (foundation, pipeline, plugin) and scenes (player, recorder)
- `test/`: Integration tests and scenario tests
- `tests/`: Unit tests for core components

### Common Patterns
- Use `Meta` class for metadata management (interface/inner_api/meta/meta.h)
- Use `AVBuffer` for audio/video data (src/buffer/avbuffer/)
- Use `Pipeline` for media processing flow (interface/inner_api/pipeline/pipeline.h)
- Use `Filter` for pipeline nodes (interface/inner_api/filter/filter.h)
- State machine pattern for player/recorder states

### Cross-Platform Considerations
- Use `osal/` abstraction layer for OS-specific operations
- Check `MEDIA_OHOS` define for OHOS-specific code
- Use `OHOS_LITE` define for lite system builds
- Support both standard and lite system configurations