cmake_minimum_required(VERSION 3.2)
set(CMAKE_CXX_STANDARD 11)
add_compile_options(-Wno-deprecated-declarations)

# 继承主目录编译选项
add_compile_options(-Wno-deprecated-declarations)
add_definitions(-DUSE_FFMPEG=1)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# 检查主目录关键变量是否传递（确保 bmutility 可用）
set(REQUIRED_VARS
  ffmpeg_inc_dirs ffmpeg_link_dirs ffmpeg_link_libs
  opencv_inc_dirs opencv_link_libs
  CUDA_INCLUDE_DIRS CUDA_LIBRARIES
  TensorRT_INCLUDE_DIRS TensorRT_LIBRARIES
  OpenCV_INCLUDE_DIRS OpenCV_LIBS
)
foreach(var ${REQUIRED_VARS})
  if(NOT DEFINED ${var})
    message(FATAL_ERROR "主目录未传递变量 ${var}，bmutility 无法使用")
  endif()
endforeach()

# 将主目录变量传递给 bmutility 子目录（关键）
foreach(var ${REQUIRED_VARS})
  set(${var} ${${var}} )
endforeach()

# 传递 TPU/跟踪器等选项
if(DEFINED USE_TPUKERNEL)
  set(USE_TPUKERNEL ${USE_TPUKERNEL} )
endif()
if(DEFINED HAVE_TRACKER)
  set(HAVE_TRACKER ${HAVE_TRACKER} )
endif()

# 添加 bmutility 子目录（此时变量已传递，bmutility 可直接使用）
add_subdirectory(bmutility)

# 条件添加 tracker 子目录
if(HAVE_TRACKER)
  add_subdirectory(tracker)
endif()