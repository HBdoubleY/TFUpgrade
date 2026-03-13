file(GLOB_RECURSE LVGL-GUI_SOURCES "*.cpp" "*.c")
add_library(lvgl-gui_lib STATIC ${LVGL-GUI_SOURCES})