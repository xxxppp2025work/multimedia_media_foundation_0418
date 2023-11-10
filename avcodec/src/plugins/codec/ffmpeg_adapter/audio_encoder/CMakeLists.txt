cmake_minimum_required(VERSION 3.10)
project(CodecEncPlugins)

# 设置编译选项
set(CMAKE_CXX_STANDARD 17)

set(lib_src  audio_ffmpeg_encoder_plugin.cpp)

# 添加子目录
# add_subdirectory(./lib/)
# add_subdirectory(./lib/ffmpeg_adapter/audio_encoder)

add_definitions(-DFFmpegAudioEncoders)

set(PROJECT_PATH ../../../../../../avcodec)
set(HISTREAMER_PATH ../../../../../../)
set(3rdparty_PATH ${HISTREAMER_PATH}/../3rdparty)
set(Adapter_PATH ${HISTREAMER_PATH}/../adapter)

include_directories( ${PROJECT_PATH}/
                     ${PROJECT_PATH}/src/plugins/codec/ffmpeg
                     ${PROJECT_PATH}/src/plugins/demuxer/ffmpeg_demuxer
                     ${PROJECT_PATH}/src/plugins/sink
                     ${HISTREAMER_PATH}/interface
                     ${HISTREAMER_PATH}/interface/inner_api
                     ${3rdparty_PATH}/ohos/utils/native/base/include/
                     #${3rdparty_PATH}/ohos/foundation/graphic/surface/interfaces/kits
                     ${3rdparty_PATH}/ohos/foundation/utils/interfaces/kits
                     ${3rdparty_PATH}/ohos/foundation/graphic/utils/interfaces/kits
                     ${3rdparty_PATH}/ohos/foundation/graphic/standard/interfaces/innerkits/surface
                     ${3rdparty_PATH}/ohos/third_party/bounds_checking_function/include
                     ${3rdparty_PATH}/ohos/foundation/graphic/standard/interfaces/innerkits/common
                     ${3rdparty_PATH}/ohos/drivers/peripheral/display/interfaces/include
                     ${3rdparty_PATH}/ohos/drivers/peripheral/base
                     ${Adapter_PATH}/windows
                     ${3rdparty_PATH}/ffmpeg/include
                    ../utils                   
                    )

# 指定生成动态库的名称和输出路径
set(PROJECT_BINARY_DIR "./")
set(LIBRARY_OUTPUT_PATH ${PROJECT_BINARY_DIR}/libso)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${LIBRARY_OUTPUT_PATH})

# 生成动态库
add_library(CodecEncPlugins SHARED ${lib_src})  # 将${SOURCES}替换为实际的源文件列表

# 链接其他库（如果需要）
target_link_libraries(CodecEncPlugins ffmpeg_adapter plugin)