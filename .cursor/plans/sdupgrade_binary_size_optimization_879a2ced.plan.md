---
name: SDUpgrade Binary Size Optimization
overview: 通过修改 CMakeLists.txt 排除无用源文件、移除不必要的动态库链接、添加 -ffunction-sections/-fdata-sections 编译选项、以及优化 C++ 代码中的重量级特性（std::regex, iostream），预计可将 strip 后的二进制从 178KB 减小到约 80-100KB（节省 40-55%）。
todos:
  - id: cmake-sources
    content: 修改 CMakeLists.txt 中 lvgl-gui 源文件收集方式，排除 demos/examples/tests/未用驱动
    status: completed
  - id: compile-sections
    content: 在 CMakeLists.txt 中添加 -ffunction-sections 和 -fdata-sections 编译选项
    status: completed
  - id: remove-regex
    content: SDUpgradeManager.cpp 中移除 std::regex，改用 strstr 或简单字符串匹配
    status: completed
  - id: remove-iostream
    content: SDUpgradeManager.cpp/.h 中将 iostream/cout/cerr 替换为 printf/fprintf
    status: completed
  - id: remove-unused-libs
    content: CMakeLists.txt 中移除 5 个未使用的动态库链接
    status: completed
  - id: lvconf-tune
    content: lv_conf.h 微调：关闭 TEXT_SELECTION, LONG_TXT_HINT, FONT_FMT_TXT_LARGE, FONT_PLACEHOLDER, SPRINTF_CUSTOM 等
    status: completed
  - id: remove-touch
    content: 移除 lvgl_main.c 中 evdev 输入初始化和触摸回调代码，从源文件列表移除 evdev.c
    status: completed
  - id: fix-buildsh
    content: 修复 build.sh 中 PROJECT_NAME 未定义的问题
    status: completed
isProject: false
---

# SDUpgrade 二进制体积优化方案

## 当前状态分析

- Strip 后体积：**178,284 字节 (~174KB)**
- 编译选项已有：`-Os`, `-flto`, `--gc-sections`
- LVGL lv_conf.h 已大幅裁剪：仅启用 BAR + LABEL 控件，仅 Montserrat 24 字体

## 问题诊断

### 问题 1：GLOB_RECURSE 编译了大量无用源文件（影响最大）

[CMakeLists.txt](CMakeLists.txt) 第 120 行使用 `file(GLOB_RECURSE ... "lvgl-gui/*.c")` 会编译 lvgl-gui/ 下的 **全部 480 个 .c 文件**，包括：

- `lvgl/demos/` - 63 个文件（含 music demo 的 52 个图片资源 .c）
- `lvgl/examples/` - 171 个文件
- `lvgl/tests/` - 29 个文件
- `lv_drivers/` 中 23 个未使用的显示/输入驱动（SDL, DRM, fbdev, GTK, Wayland, Win32 等）

虽然 `lv_conf.h` 通过 `#if LV_USE_XXX` 在预处理阶段排除了代码体，但很多文件中仍有全局变量、静态数据和少量不受条件编译保护的代码会被编入。Demo/Example/Test 文件中某些代码不受 `LV_USE_DEMO`_* 宏保护。

**修改方案**：将 `"${CMAKE_SOURCE_DIR}/lvgl-gui/*.c"` 替换为精确的源文件列表：

```cmake
file(GLOB_RECURSE LVGL_CORE_SOURCES "${CMAKE_SOURCE_DIR}/lvgl-gui/lvgl/src/*.c")
set(LVGL_DRIVER_SOURCES
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunxifb.c
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunxig2d.c
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/display/sunximem.c
    ${CMAKE_SOURCE_DIR}/lvgl-gui/lv_drivers/indev/evdev.c
)
set(LVGL_APP_SOURCES ${CMAKE_SOURCE_DIR}/lvgl-gui/lvgl_main.c)
```

**预估节省**：~20-40KB（demos/examples/tests 中的数据表、未保护代码、符号表开销）

### 问题 2：缺少 -ffunction-sections / -fdata-sections

当前有 `--gc-sections` 链接选项，但编译时缺少配套的 `-ffunction-sections` 和 `-fdata-sections`。没有这两个选项，链接器无法以函数/数据粒度移除未引用的代码段，`--gc-sections` 形同虚设。

**修改方案**：在 [CMakeLists.txt](CMakeLists.txt) 第 29-47 行的 `add_compile_options()` 中添加：

```cmake
-ffunction-sections
-fdata-sections
```

**预估节省**：~10-20KB（配合源文件精确裁剪后，对 LVGL core 中未使用的 widget/draw 代码进行段级回收）

### 问题 3：链接了 5 个完全未使用的动态库

[CMakeLists.txt](CMakeLists.txt) 第 170-174 行链接了 `libglog.so`, `libasound.so`, `libunwind.so`, `libz.so`, `libawion.so`，但项目源码中 **没有任何一处** 引用这些库的符号。

**修改方案**：注释或移除这 5 行：

```cmake
# ${CMAKE_SOURCE_DIR}/share_lib/libglog.so
# ${CMAKE_SOURCE_DIR}/share_lib/libasound.so
# ${CMAKE_SOURCE_DIR}/share_lib/libunwind.so
# ${CMAKE_SOURCE_DIR}/share_lib/libz.so
# ${CMAKE_SOURCE_DIR}/share_lib/libawion.so
```

**预估节省**：对 strip 后的静态体积影响较小（~1-2KB PLT/GOT 条目），但减少运行时依赖，提升启动速度。

### 问题 4：C++ std::regex 引入巨大体积开销

[SDUpgradeManager.cpp](dependencies/SDUpgradeManager.cpp) 第 8、292-296 行使用了 `<regex>`，这是 C++标准库中体积最大的组件之一。在 musl + libstdc++ 环境下，`std::regex` 可引入 **30-60KB** 的代码。

该功能仅用于 `get_pids_by_cmdline()` 中按正则匹配进程名，完全可以用 `strstr()` 或 `fnmatch()` 替代。

**修改方案**：将 `std::regex_search` 替换为 `strstr`（简单子串匹配足够），移除 `#include <regex>`。

**预估节省**：~30-50KB（这是单项最大优化点之一）

### 问题 5：C++ iostream 大量使用

[SDUpgradeManager.cpp](dependencies/SDUpgradeManager.cpp) 中有 70+ 处使用 `std::cout`/`std::cerr`/`std::endl`，iostream 库在静态链接时引入约 10-20KB 的初始化和格式化代码。

**修改方案**：将所有 `std::cout << ... << std::endl` 替换为 `printf()`/`fprintf(stderr, ...)`，移除 `#include <iostream>`。

**预估节省**：~5-15KB

### 问题 6：lv_conf.h 可进一步微调

- `LV_LABEL_TEXT_SELECTION 1` - 文本选中功能，升级 UI 不需要 -> 设为 0
- `LV_LABEL_LONG_TXT_HINT 1` - 长文本加速绘制提示，文本较短不需要 -> 设为 0
- `LV_DRAW_COMPLEX 1` - 圆角、阴影、渐变等复杂绘制引擎；你的 UI 使用了圆角（radius），所以不能完全关闭。但如果能接受无圆角，可设为 0 节省约 5-10KB
- `LV_COLOR_SCREEN_TRANSP 1` - 透明背景支持；如不需要可设为 0
- `LV_FONT_FMT_TXT_LARGE 1` - 大字体支持；Montserrat 24 不需要此选项 -> 设为 0
- `LV_USE_FONT_PLACEHOLDER 1` - 缺失字形占位符；可设为 0
- `LV_SPRINTF_CUSTOM 0` - 使用 LVGL 内置 snprintf；设为 1 使用系统的更小

**预估节省**：~3-8KB

### 问题 7：触摸功能代码可移除

[lvgl_main.c](lvgl-gui/lvgl_main.c) 中初始化了 evdev 输入设备和 `lv_touch_feedback_cb` 回调。既然不用触摸，可以完全移除输入设备初始化（第 135-142 行）和回调函数（第 56-88 行），也不需要编译 `evdev.c`。

**预估节省**：~1-2KB

### 问题 8：build.sh 中 strip 命令 PROJECT_NAME 未定义

[build.sh](build.sh) 第 46-51 行引用 `${PROJECT_NAME}` 但未在 shell 中定义，strip 逻辑不生效。应添加 `PROJECT_NAME="SDUpgrade"` 或直接硬编码路径。

## 优化空间总结


| 优化项                                    | 预估节省    | 难度        |
| -------------------------------------- | ------- | --------- |
| 排除 demos/examples/tests/未用驱动           | 20-40KB | 低         |
| 添加 -ffunction-sections/-fdata-sections | 10-20KB | 极低        |
| 移除 std::regex，改用 strstr                | 30-50KB | 低         |
| 移除 iostream，改用 printf                  | 5-15KB  | 中（70+处修改） |
| 移除未使用动态库链接                             | 1-2KB   | 极低        |
| lv_conf.h 微调                           | 3-8KB   | 低         |
| 移除触摸相关代码和 evdev                        | 1-2KB   | 低         |


**总预估**：可从 178KB 降至约 **80-120KB**，节省 **33-55%**。

其中 **最有效的三项**（投入产出比最高）：

1. 精确指定 LVGL 源文件（排除 demos/examples/tests）
2. 移除 `std::regex` 改用 `strstr`
3. 添加 `-ffunction-sections` + `-fdata-sections`

## 实施顺序建议

先做容易验证的改动，逐步测量效果。