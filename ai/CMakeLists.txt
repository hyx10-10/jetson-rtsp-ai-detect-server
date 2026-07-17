cmake_minimum_required(VERSION 3.2)  # 提升版本以支持现代特性
set(CMAKE_CXX_STANDARD 11)
project(AI_Pipeline LANGUAGES C CXX CUDA)  # 指定 C/C++/CUDA 语言支持
# 为所有目标添加链接器选项（递归查找依赖）
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--copy-dt-needed-entries")
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--copy-dt-needed-entries")

# 项目选项（可传递给子目录）
option(CUDA_USE_STATIC_CUDA_RUNTIME "使用静态CUDA运行时" OFF)
option(USE_TPU_KERNEL "启用TPU内核后处理" OFF)
set(TARGET_ARCH "arm64" CACHE STRING "目标架构（arm64/x86_64）")  # 显式定义为缓存变量，子目录可见

# 编译标准与选项
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CUDA_STANDARD 11)
set(CMAKE_CUDA_STANDARD_REQUIRED ON)

add_compile_options(
  -Wno-deprecated-declarations
  -fPIC
  -fpermissive
)

# 路径变量（集中管理，方便修改）
set(TOP ${CMAKE_SOURCE_DIR})
set(COMMON_TOP ${TOP}/modules)
set(THIRD_PARTY_DIR ${TOP}/third_party)

# 包含目录（优先使用目标属性，减少全局污染）
include_directories(
  ${TOP}/include
  ${TOP}/common
  ${TOP}/yolov5s6
  ${COMMON_TOP}
  ${THIRD_PARTY_DIR}/jsoncpp
  ${THIRD_PARTY_DIR}/live555
  /usr/include/aarch64-linux-gnu  # ARM64系统头文件
  /usr/local/cuda/include
)

# 链接目录（仅全局必要路径）
link_directories(
  /usr/lib/aarch64-linux-gnu  # ARM64核心库路径
  /usr/local/cuda/lib64
  ${TOP}/lib
)

# -------------------------- 依赖查找与变量封装 --------------------------
# 1. OpenCV（定义子目录可用变量）
find_package(OpenCV REQUIRED)
if(NOT OpenCV_FOUND)
  message(FATAL_ERROR "OpenCV 未找到")
endif()
set(opencv_inc_dirs ${OpenCV_INCLUDE_DIRS} )  # 传递给子目录
set(opencv_link_libs ${OpenCV_LIBS} )
message(STATUS "OpenCV 包含目录: ${opencv_inc_dirs}")
message(STATUS "OpenCV 链接库: ${opencv_link_libs}")

# 2. CUDA（使用标准变量，确保子目录可见）
find_package(CUDA 11.0 REQUIRED)
if(NOT CUDA_FOUND)
  message(FATAL_ERROR "CUDA 未找到")
endif()
# 显式传递CUDA变量（子目录可直接使用）
set(CUDA_INCLUDE_DIRS ${CUDA_INCLUDE_DIRS} )
set(CUDA_LIBRARIES ${CUDA_LIBRARIES} )
# 配置CUDA架构（适配Jetson Orin的sm_87）
set(CUDA_NVCC_FLAGS 
  ${CUDA_NVCC_FLAGS}
  -std=c++11
  -gencode arch=compute_87,code=sm_87
)
message(STATUS "CUDA 包含目录: ${CUDA_INCLUDE_DIRS}")

# 3. TensorRT（显式查找并定义变量）
find_path(TensorRT_INCLUDE_DIRS NvInfer.h
  HINTS /usr/include/aarch64-linux-gnu /usr/local/TensorRT/include $ENV{TENSORRT_ROOT}/include
)
find_library(TensorRT_LIBRARIES nvinfer
  HINTS /usr/lib/aarch64-linux-gnu /usr/local/TensorRT/lib $ENV{TENSORRT_ROOT}/lib
)
if(NOT TensorRT_INCLUDE_DIRS OR NOT TensorRT_LIBRARIES)
  message(FATAL_ERROR "TensorRT 未找到")
endif()
# 传递给子目录
set(TensorRT_INCLUDE_DIRS ${TensorRT_INCLUDE_DIRS} )
set(TensorRT_LIBRARIES ${TensorRT_LIBRARIES} )
message(STATUS "TensorRT 包含目录: ${TensorRT_INCLUDE_DIRS}")
message(STATUS "TensorRT 链接库: ${TensorRT_LIBRARIES}")

# myplugins
cuda_add_library(myplugins SHARED ${PROJECT_SOURCE_DIR}/yolov5s6/yololayer.cu)
target_link_libraries(myplugins nvinfer cudart)


# 4. FFmpeg（通过pkg-config，封装变量传递）
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED 
  libavutil libavcodec libavformat libavdevice 
  libavfilter libswscale libswresample libpostproc
)
if(NOT FFMPEG_FOUND)
  message(FATAL_ERROR "FFmpeg 未找到")
endif()
# 定义子目录可用的FFmpeg变量
set(ffmpeg_inc_dirs ${FFMPEG_INCLUDE_DIRS})
set(ffmpeg_link_dirs ${FFMPEG_LIBRARY_DIRS})
set(ffmpeg_link_libs ${FFMPEG_LIBRARIES})
link_directories(${FFMPEG_LIBRARY_DIRS})  # 全局链接FFmpeg目录
message(STATUS "FFmpeg 包含目录: ${ffmpeg_inc_dirs}")
message(STATUS "FFmpeg 链接库: ${ffmpeg_link_libs}")

# -------------------------- TPU选项与变量传递 --------------------------
if(USE_TPU_KERNEL)
  include(CheckCXXSymbolExists)
  set(CMAKE_REQUIRED_INCLUDES ${libsophon_inc_dirs})
  check_cxx_symbol_exists(FUNC_MAX_NAME_LEN "bmlib_runtime.h" TPUKERNEL)
  
  if(TPUKERNEL)
    set(USE_TPUKERNEL ON)
    message(STATUS "启用TPU内核后处理支持")
  else()
    set(USE_TPUKERNEL OFF)
    message(STATUS "禁用TPU内核后处理支持 - 符号未找到")
  endif()
else()
  set(USE_TPUKERNEL OFF)
endif()
set(USE_TPUKERNEL ${USE_TPUKERNEL} )  # 传递给子目录

# -------------------------- 子目录添加与变量传递 --------------------------
# 添加子目录时，确保父目录变量已定义且传递
add_subdirectory(modules)
add_subdirectory(third_party/jsoncpp)
add_subdirectory(third_party/live555)
add_subdirectory(examples)

