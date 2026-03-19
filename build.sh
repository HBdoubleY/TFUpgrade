#!/bin/bash
# SDUpgrade/build.sh

set -e

# 获取脚本所在目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SCRIPT_DIR}/build"
OUTPUT_DIR="${SCRIPT_DIR}/output"

# 项目名称（与CMakeLists.txt中project()保持一致）
PROJECT_NAME="SDUpgrade"

# 工具链设置
TOOLCHAIN_PATH="${SCRIPT_DIR}/toolchain-sunxi-musl/toolchain/bin"
TOOLCHAIN_PREFIX="arm-openwrt-linux-muslgnueabi-"

# 清理旧构建
if [ "$1" = "clean" ]; then
    echo "Cleaning build directory..."
    rm -rf ${BUILD_DIR} ${OUTPUT_DIR}
    exit 0
fi

# 创建构建目录
mkdir -p ${BUILD_DIR}
mkdir -p ${OUTPUT_DIR}

# 进入构建目录
cd ${BUILD_DIR}

# 配置CMake（使用工具链文件）
echo "Configuring CMake with cross-compilation..."
cmake .. \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX=${OUTPUT_DIR} \
    -DCMAKE_C_COMPILER=${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}gcc \
    -DCMAKE_CXX_COMPILER=${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}g++

# 编译
echo "Building project..."
make -j$(nproc)

# 安装到输出目录
echo "Installing to ${OUTPUT_DIR}..."
make install

# 创建strip版本
if [ -f "${OUTPUT_DIR}/bin/${PROJECT_NAME}" ]; then
    echo "Creating stripped version..."
    ${TOOLCHAIN_PATH}/${TOOLCHAIN_PREFIX}strip \
        "${OUTPUT_DIR}/bin/${PROJECT_NAME}" \
        -o "${OUTPUT_DIR}/bin/${PROJECT_NAME}_stripped"
fi

echo "Build completed!"
echo "Binary location: ${OUTPUT_DIR}/bin/${PROJECT_NAME}"