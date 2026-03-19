# v853_hyby/CMakeLists.txt
# 默认使用 Release
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

cmake_minimum_required(VERSION 3.10)
project(SDUpgrade VERSION 1.0.0 LANGUAGES C CXX)

# 设置交叉编译工具链
set(TOOLCHAIN_PATH "${CMAKE_SOURCE_DIR}/toolchain-sunxi-musl/toolchain/bin")
set(TOOLCHAIN_PREFIX "arm-openwrt-linux-muslgnueabi-")


set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER "${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}gcc")
set(CMAKE_CXX_COMPILER "${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}g++")
set(CMAKE_AR "${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}ar")
set(CMAKE_STRIP "${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}strip")

# 编译选项
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 全局编译选项（直接从原Makefile复制）
add_compile_options(
    -flto
    -Os
    -pipe
    -march=armv7-a
    -mtune=cortex-a7
    -mfpu=neon
    -fno-caller-saves
    -Wno-unused-result
    -mfloat-abi=hard
    -Wformat
    -Werror=format-security
    -fstack-protector
    -ffunction-sections
    -fdata-sections
    -Wl,-z,now
    -Wl,-z,relro
    -Wl,-z,stack-size=10485760
    -Wno-implicit-function-declaration
    -Wno-int-conversion
)

# 全局链接选项
add_link_options(
    -flto
    -Wl,--gc-sections
    -Wl,-z,stack-size=10485760
)

# 全志芯片定义
add_definitions(-DAWCHIP=0x1886)  # AW_V853

# 添加全志SDK头文件路径
include_directories(
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/libawlist
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/libawnn_full
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/libawaiisp
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/include/utils
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/include/media
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/include
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/include
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/include/component
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libisp
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libisp/include/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libisp/isp_dev
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libisp/include/V4l2Camera
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libisp/isp_tuning
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libISE/include/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/include_stream
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/include_FsWriter
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libcedarc/include
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/include_muxer
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libResample/include
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libcedarx/libcore/common/iniparser
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/sample/configfileparser/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/system/public/include
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/system/public/libion/include/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/system/private/rtsp/IPCProgram/interface/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/utils/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/camera/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/bdii/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/eis/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/ise/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/motion/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/player/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/recorder/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/thumbretriever/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/usbcamera/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/framework/include/media/videoresizer/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/LIBRARY/libADAS/include/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/system/public/include/vo/
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/include/eyesee-mpp/middleware/media/include/utils/
)

# 添加项目自己的头文件目录
include_directories(
    ${CMAKE_SOURCE_DIR}/main
    ${CMAKE_SOURCE_DIR}/logic
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/lvgl-gui
    ${CMAKE_SOURCE_DIR}/aw_pack_src
)

# 查找所有的源文件（递归）
file(GLOB_RECURSE APP_SOURCES
    "${CMAKE_SOURCE_DIR}/main/*.cpp"
    "${CMAKE_SOURCE_DIR}/main/*.c"
    "${CMAKE_SOURCE_DIR}/logic/*.cpp"
    "${CMAKE_SOURCE_DIR}/logic/*.c"
    "${CMAKE_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_SOURCE_DIR}/src/*.c"
    "${CMAKE_SOURCE_DIR}/res/*.c"
    "${CMAKE_SOURCE_DIR}/dependencies/*.cpp"
    "${CMAKE_SOURCE_DIR}/dependencies/*.c"
)

# LVGL: 仅编译核心库源码，排除 demos/examples/tests
file(GLOB_RECURSE LVGL_CORE_SOURCES "${CMAKE_SOURCE_DIR}/lvgl-gui/lvgl/src/*.c")

# LVGL 驱动: 仅编译实际使用的 sunxifb 显示驱动
set(LVGL_DRIVER_SOURCES
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunxifb.c
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunxig2d.c
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunximem.c
)

# LVGL 应用层入口
set(LVGL_APP_SOURCES ${CMAKE_SOURCE_DIR}/lvgl-gui/lvgl_main.c)

list(APPEND APP_SOURCES ${LVGL_CORE_SOURCES} ${LVGL_DRIVER_SOURCES} ${LVGL_APP_SOURCES})

# 创建可执行文件
add_executable(${PROJECT_NAME} ${APP_SOURCES})

# 查找所有的全志静态库
file(GLOB_RECURSE AW_MPP_STATIC_LIBS
    "${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/lib/eyesee-mpp/*.a"
    "${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/lib/libawaiisp/*.a"
)

# 添加库搜索路径
link_directories(
    ${CMAKE_SOURCE_DIR}/share_lib
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/lib/eyesee-mpp
    ${CMAKE_SOURCE_DIR}/aw_pack_src/lib_aw/lib/libawaiisp
)

# 首先检查库文件是否存在
message(STATUS "xxxxxxxChecking library directory: ${CMAKE_SOURCE_DIR}/share_lib")
file(GLOB SHARED_LIBS "${CMAKE_SOURCE_DIR}/share_lib/*.so")
message(STATUS "xxxxxxxFound shared libraries: ${SHARED_LIBS}")


# ------------- 链接库：仅动态依赖板子已有 .so -------------
target_link_libraries(${PROJECT_NAME} PRIVATE
    # 静态库部分
    # -Wl,-Bstatic
    # -Wl,--whole-archive
    # ${AW_MPP_STATIC_LIBS}
    # -Wl,--no-whole-archive
    # -Wl,-Bdynamic
    # 动态库部分
    -lpthread
    -lrt
    -ldl
    -lm
    # 以下动态库当前未使用，已移除以减小依赖
    # ${CMAKE_SOURCE_DIR}/share_lib/libglog.so
    # ${CMAKE_SOURCE_DIR}/share_lib/libasound.so
    # ${CMAKE_SOURCE_DIR}/share_lib/libunwind.so
    # ${CMAKE_SOURCE_DIR}/share_lib/libz.so
    ${CMAKE_SOURCE_DIR}/share_lib/libawion.so
)


# 安装目标（可选）
install(TARGETS ${PROJECT_NAME} DESTINATION bin)




# 在根 CMakeLists.txt 的最后添加

# # 添加子目录
# add_subdirectory(main)
# add_subdirectory(logic)
# add_subdirectory(src)

# # 创建可执行文件并链接所有库
# add_executable(${PROJECT_NAME} main.cpp)  # 或者一个空的源文件
# target_link_libraries(${PROJECT_NAME} PRIVATE
#     main_lib
#     logic_lib
#     src_lib
#     # ... 其他链接选项保持相同
# )
