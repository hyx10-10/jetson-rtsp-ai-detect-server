cmake_minimum_required(VERSION 3.2)  # 提升版本以支持现代特性
set(CMAKE_CXX_STANDARD 11)
add_compile_options(-Wno-deprecated-declarations)

project(bmutility)

# 设置当前源目录变量
set(UTILITY_TOP ${CMAKE_CURRENT_SOURCE_DIR})

# 添加编译选项
add_compile_options(-Wno-deprecated-declarations)

# 检查关键变量是否从主CMake传递过来（必须存在）
if(NOT DEFINED ffmpeg_link_dirs)
    message(FATAL_ERROR "ffmpeg_link_dirs 未定义，请在主CMake中设置")
endif()
if(NOT DEFINED OpenCV_LIBS)
    message(FATAL_ERROR "OpenCV_LIBS 未定义，请在主CMake中设置")
endif()
if(NOT DEFINED ffmpeg_inc_dirs)
    message(FATAL_ERROR "ffmpeg_inc_dirs 未定义，请在主CMake中设置")
endif()
if(NOT DEFINED opencv_inc_dirs)
    message(FATAL_ERROR "opencv_inc_dirs 未定义，请在主CMake中设置")
endif()

# 添加包含目录（仅头文件路径，不含库路径）
include_directories(
    ${UTILITY_TOP}  # 当前目录头文件（如stream_demuxer.h）
    ${common_inc_dirs}  # 公共目录
    ${ffmpeg_inc_dirs}  # FFmpeg头文件目录（主CMake传递）
    ${opencv_inc_dirs}  # OpenCV头文件目录（主CMake传递）
    ${TensorRT_INCLUDE_DIRS}  # TensorRT_INCLUDE_DIRS
)


# tensorrt
include_directories(/usr/include/x86_64-linux-gnu/)
link_directories(/usr/lib/x86_64-linux-gnu/)

# CUDA支持
find_package(CUDA REQUIRED)
include_directories(${CUDA_INCLUDE_DIRS})

# 添加链接目录（库文件所在路径）
link_directories(
    /home/nvidia/ai/lib  # 项目内库目录
    ${FFMPEG_LIBRARY_DIRS}  # FFmpeg库目录（主CMake的pkg-config结果）
    ${OpenCV_LIBRARY_DIRS}  # OpenCV库目录
    ${TensorRT_LIBRARIES}  # TensorRT库目录
)

# 打印调试信息（验证变量是否正确传递）
message(STATUS "bmutility - ffmpeg_link_libs: ${ffmpeg_link_libs}")
message(STATUS "bmutility - OpenCV_LIBS: ${OpenCV_LIBS}")
message(STATUS "bmutility - ffmpeg_inc_dirs: ${ffmpeg_inc_dirs}")
message(STATUS "bmutility - TensorRT_INCLUDE_DIRS: ${TensorRT_INCLUDE_DIRS}")
message(STATUS "bmutility - TensorRT_LIBRARIES: ${TensorRT_LIBRARIES}")

# 创建 bmutility 库（静态库，若需要动态库可改为 SHARED）
add_library(bmutility
    stream_sei.cpp
    stream_demuxer.cpp
    stream_decode.cpp
    stream_cvdecode.cpp
    bmutility_timer.cpp
    bmutility_string.cpp
)

# 设置库的头文件目录（让依赖它的目标自动继承）
target_include_directories(bmutility PUBLIC
    ${UTILITY_TOP}
    ${ffmpeg_inc_dirs}
    ${opencv_inc_dirs}
    ${CUDA_INCLUDE_DIRS}
    ${TensorRT_INCLUDE_DIRS}
)

# 链接依赖库（核心修复：使用主CMake传递的FFMPEG_LINK_LIBS）
target_link_libraries(bmutility
    # FFmpeg库（主CMake定义的变量，包含avdevice等）
    ${FFMPEG_LINK_LIBS}
    # OpenCV库（主CMake的find_package结果）
    ${OpenCV_LIBS}
    ${ffmpeg_link_libs}
    # ${opencv_link_libs}
    ${CUDA_LIBRARIES}
    ${TensorRT_LIBRARIES}
    # 系统库
    pthread  # 线程库
    mp4v2    # MP4处理库
    dl       # 动态链接库（可选，若有动态加载需求）
)

# 单元测试（保持注释，启用时取消注释）
# add_executable(stream_unittest stream_unittest.cpp)
# target_link_libraries(stream_unittest bmutility)
# 
# add_executable(base64_unittest base64_unittest.cpp)
# target_link_libraries(base64_unittest bmutility)