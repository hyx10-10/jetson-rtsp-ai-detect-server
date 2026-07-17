cmake_minimum_required(VERSION 3.2)

set(CMAKE_CXX_STANDARD 11)
add_compile_options(-Wno-deprecated-declarations)

# CUDA支持
find_package(CUDA REQUIRED)
include_directories(${CUDA_INCLUDE_DIRS})

set(rtsp_srcs 
    rtsp/BTRTSPServer.cpp 
    rtsp/Live555RtspServer.cpp
    rtsp/H264FrameSource.cpp
    rtsp/H264QueMediaSubsession.cpp
)
set(tracker_srcs 
    tracker/CKalmanTracker.cpp 
    tracker/CObjectCounter.cpp
    tracker/CSort.cpp
    tracker/Hungarian.cpp
)
set(func_srcs 
    algofuncs/EventBelt.cpp 
    algofuncs/EventEquipment.cpp
    algofuncs/EventPerson.cpp
    algofuncs/EventVehicle.cpp
    algofuncs/fire.cpp
    algofuncs/utils.cpp
    algofuncs/createMessage.cpp
    algofuncs/h264_to_mp4.cpp
    algofuncs/EventDevice.cpp
    algofuncs/fog_move.cpp
)


set(src_files main.cpp worker.cpp yolov5s.cpp process.cpp stitch.cpp encoder.cpp ${rtsp_srcs} ${tracker_srcs} ${func_srcs})

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g")

if(USE_DEBUG)
    add_definitions(-DUSE_DEBUG=1)
endif()

include_directories(
        ${TOP}/third_party/live555/liveMedia/include/
        ${TOP}/third_party/live555/groupsock/include/
        ${TOP}/third_party/live555/UsageEnvironment/include/
        ${TOP}/third_party/live555/BasicUsageEnvironment/include/
        ${TOP}/third_party/live555/mediaServer/
        ${TOP}/examples/algofuncs/
)

include_directories(${common_inc_dirs} ${ffmpeg_inc_dirs} ${opencv_inc_dirs})
include_directories(/usr/include/curl)
include_directories(/usr/local/include/opencv4/opencv2)
include_directories(/usr/local/include/opencv4/opencv2/video)
include_directories(/usr/local/include/opencv4/opencv2/video/tracking)

link_directories(
    ${FFMPEG_LIBRARY_DIRS}    # FFmpeg库路径（主CMake的pkg_check_modules结果）
    ${OpenCV_LIBRARY_DIRS}    # OpenCV库路径（主CMake的find_package结果）
    ${CUDA_LIBRARY_DIRS}      # CUDA库路径
    ${LIBRARY_OUTPUT_PATH}    # 主CMake定义的库输出路径（如myplugins所在目录）
)

# -------------------- 可执行文件配置 --------------------
add_executable(xjtu_ai ${src_files})

# 移除昇腾相关库，添加CUDA库
target_link_libraries(xjtu_ai 
    bmutility
    live555
    ${OpenCV_LIBS}    
    ${ffmpeg_link_libs} 
    jsoncpp 
    pthread 
    curl
    dl
    myplugins         # 添加TensorRT插件库
    nvinfer
    cudart
   
)

# 设置RPATH确保运行时找到库
set_target_properties(xjtu_ai PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"  # 构建目录下的 bin 文件夹
    INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib;${CUDA_LIBRARY_DIRS};${OpenCV_LIBRARY_DIRS}"
    BUILD_WITH_INSTALL_RPATH TRUE
)