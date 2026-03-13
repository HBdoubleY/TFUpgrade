# v853_hyby/main/CMakeLists.txt
file(GLOB MAIN_SOURCES "*.cpp" "*.c")
add_library(main_lib STATIC ${MAIN_SOURCES})