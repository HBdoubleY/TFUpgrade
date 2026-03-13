# v853_hyby/src/CMakeLists.txt
# 查找所有子目录的源文件
file(GLOB_RECURSE DEPENDENCIES_SOURCES "*.cpp" "*.c")
add_library(dependencies_lib STATIC ${DEPENDENCIES_SOURCES})