#pragma once

#include "../lvgl-gui/lvgl/demos/lv_demos.h"
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// 颜色定义
#define UI_COLOR_BG         lv_color_make(0x1E, 0x1E, 0x1E)             // 深灰色背景
#define UI_COLOR_PRIMARY    lv_color_make(0x00, 0x7A, 0xFF)             // 蓝色主题
#define UI_COLOR_SUCCESS    lv_color_make(0x4C, 0xAF, 0x50)             // 绿色成功
#define UI_COLOR_ERROR      lv_color_make(0xF4, 0x43, 0x36)             // 红色错误
#define UI_COLOR_WARNING    lv_color_make(0xFF, 0x98, 0x00)             // 橙色警告
#define UI_COLOR_TEXT_WHITE lv_color_make(0xFF, 0xFF, 0xFF)             // 白色文字

typedef struct {
    lv_obj_t* progress_window;           // 进度窗口对象
    lv_obj_t* progress_bar;
    lv_obj_t* progress_label;
    lv_obj_t* status_label;
    lv_obj_t* warning_label;
    lv_obj_t* percent_label;
} UpgradeUI_t;

extern UpgradeUI_t upui;

// 更新进度条和状态信息
void upgrade_ui_update_progress(int percent, const char* message);

void upgrade_ui_show_message(const char* title, const char* message, bool error);

void upgrade_ui_create_progress_window(void);

bool upgrade_ui_is_ready(void);

void upgrade_ui_pump(void);

// // 初始化升级UI
// void upgrade_ui_init(void);

// 关闭进度窗口
void upgrade_ui_close_progress_window(void);

// // 销毁所有UI资源
// void upgrade_ui_cleanup(void);

// // 检查UI是否已初始化
// bool upgrade_ui_is_initialized(void);

// 设置回调函数（用于将UI事件传递给C++代码）
typedef void (*UpgradeUICallback)(int event, const char* data);
void upgrade_ui_set_callback(UpgradeUICallback callback);

#ifdef __cplusplus
}
#endif
