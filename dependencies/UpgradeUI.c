// UpgradeUI.c - 完整修复版
#include "UpgradeUI.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

UpgradeUI_t upui;

typedef struct {
    bool has_progress;
    int progress_percent;
    char progress_message[128];

    bool has_message;
    bool message_error;
    char message_title[64];
    char message_body[256];
} UpgradeUIPending;

static UpgradeUIPending g_pending;
static pthread_mutex_t g_pending_mutex = PTHREAD_MUTEX_INITIALIZER;
static volatile bool g_ui_ready = false;

bool upgrade_ui_is_ready(void) {
    return g_ui_ready;
}

void upgrade_ui_pump(void) {
    UpgradeUIPending local;
    memset(&local, 0, sizeof(local));

    pthread_mutex_lock(&g_pending_mutex);
    local = g_pending;
    memset(&g_pending, 0, sizeof(g_pending));
    pthread_mutex_unlock(&g_pending_mutex);

    if (local.has_progress) {
        if (!lv_obj_is_valid(upui.progress_window)) {
            return;
        }

        if (upui.progress_bar && lv_obj_is_valid(upui.progress_bar)) {
            lv_bar_set_value(upui.progress_bar, local.progress_percent, LV_ANIM_OFF);
        }

        if (upui.percent_label && lv_obj_is_valid(upui.percent_label)) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%d%%", local.progress_percent);
            lv_label_set_text(upui.percent_label, buf);
        }

        if (upui.status_label && lv_obj_is_valid(upui.status_label)) {
            lv_label_set_text(upui.status_label, local.progress_message);
        }

        if (upui.progress_label && lv_obj_is_valid(upui.progress_label)) {
            char desc[64];
            if (local.progress_percent < 30) {
                snprintf(desc, sizeof(desc), "Preparing...");
            } else if (local.progress_percent < 70) {
                snprintf(desc, sizeof(desc), "Copying...");
            } else if (local.progress_percent < 90) {
                snprintf(desc, sizeof(desc), "Verifying...");
            } else {
                snprintf(desc, sizeof(desc), "Finishing...");
            }
            lv_label_set_text(upui.progress_label, desc);
        }
    }

    if (local.has_message) {
        printf("[UpgradeUI] Showing message: %s - %s\n", local.message_title, local.message_body);

        if (upui.progress_window && lv_obj_is_valid(upui.progress_window)) {
            upgrade_ui_close_progress_window();
        }

        lv_obj_t* scr = lv_scr_act();
        if (scr) {
            lv_obj_clean(scr);
        }

        lv_obj_t* msg_box = lv_obj_create(lv_scr_act());
        lv_obj_set_size(msg_box, 400, 250);
        lv_obj_align(msg_box, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_style_bg_color(msg_box, UI_COLOR_BG, 0);
        lv_obj_set_style_radius(msg_box, 10, 0);
        lv_obj_set_style_border_width(msg_box, 2, 0);
        lv_obj_set_style_border_color(msg_box, local.message_error ? UI_COLOR_ERROR : UI_COLOR_SUCCESS, 0);

        lv_obj_clear_flag(msg_box, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_t* title_label = lv_label_create(msg_box);
        lv_label_set_text(title_label, local.message_title[0] ? local.message_title : "Reminder");
        lv_obj_set_style_text_font(title_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(title_label, local.message_error ? UI_COLOR_ERROR : UI_COLOR_SUCCESS, 0);
        lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 20);

        lv_obj_t* msg_label = lv_label_create(msg_box);
        lv_label_set_text(msg_label, local.message_body);
        lv_obj_set_style_text_font(msg_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(msg_label, UI_COLOR_TEXT_WHITE, 0);
        lv_obj_set_width(msg_label, 350);
        lv_obj_align(msg_label, LV_ALIGN_TOP_MID, 0, 70);
        lv_label_set_long_mode(msg_label, LV_LABEL_LONG_WRAP);
        lv_obj_set_style_text_align(msg_label, LV_TEXT_ALIGN_CENTER, 0);

        lv_obj_t* icon_label = lv_label_create(msg_box);
        lv_label_set_text(icon_label, local.message_error ? LV_SYMBOL_CLOSE : LV_SYMBOL_OK);
        lv_obj_set_style_text_font(icon_label, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(icon_label, local.message_error ? UI_COLOR_ERROR : UI_COLOR_SUCCESS, 0);
        lv_obj_align(icon_label, LV_ALIGN_BOTTOM_MID, 0, -60);

        if (!local.message_error) {
            lv_obj_t* countdown_label = lv_label_create(msg_box);
            lv_label_set_text(countdown_label, "Restart in 3 seconds...");
            lv_obj_set_style_text_font(countdown_label, &lv_font_montserrat_24, 0);
            lv_obj_set_style_text_color(countdown_label, lv_color_hex(0x888888), 0);
            lv_obj_align_to(countdown_label, icon_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 30);
        }

        printf("[UpgradeUI] Message displayed\n");
    }
}

void upgrade_ui_update_progress(int percent, const char* message) {
    pthread_mutex_lock(&g_pending_mutex);
    g_pending.has_progress = true;
    g_pending.progress_percent = percent;
    if (message) {
        strncpy(g_pending.progress_message, message, sizeof(g_pending.progress_message)-1);
        g_pending.progress_message[sizeof(g_pending.progress_message)-1] = '\0';
    } else {
        g_pending.progress_message[0] = '\0';
    }
    pthread_mutex_unlock(&g_pending_mutex);
}

void upgrade_ui_show_message(const char* title, const char* message, bool error) {
    pthread_mutex_lock(&g_pending_mutex);
    g_pending.has_message = true;
    g_pending.message_error = error;
    if (title) {
        strncpy(g_pending.message_title, title, sizeof(g_pending.message_title)-1);
        g_pending.message_title[sizeof(g_pending.message_title)-1] = '\0';
    } else {
        g_pending.message_title[0] = '\0';
    }
    if (message) {
        strncpy(g_pending.message_body, message, sizeof(g_pending.message_body)-1);
        g_pending.message_body[sizeof(g_pending.message_body)-1] = '\0';
    } else {
        g_pending.message_body[0] = '\0';
    }
    pthread_mutex_unlock(&g_pending_mutex);
}

// 关闭进度窗口
void upgrade_ui_close_progress_window(void) {
    if (upui.progress_window && lv_obj_is_valid(upui.progress_window)) {
        lv_obj_add_flag(upui.progress_window, LV_OBJ_FLAG_HIDDEN);
        lv_obj_del(upui.progress_window);
        upui.progress_window = NULL;
        upui.progress_bar = NULL;
        upui.progress_label = NULL;
        upui.status_label = NULL;
        upui.warning_label = NULL;
        upui.percent_label = NULL;

        printf("[UpgradeUI] Progress window closed\n");
    }
}

// // 销毁所有UI资源
// void upgrade_ui_cleanup(void) {
//     upgrade_ui_close_progress_window();
//     ui_initialized = false;
//     printf("[UpgradeUI] UI cleanup completed\n");
// }




// 创建升级进度窗口
void upgrade_ui_create_progress_window(void) {
    printf("[UpgradeUI] Creating progress window...\n");
    memset(&upui, 0, sizeof(upui));

    // 在创建新UI前，先清理屏幕
    lv_obj_t* scr = lv_scr_act();
    if (scr) {
        lv_obj_clean(scr);
    }

    // 创建主窗口
    upui.progress_window = lv_obj_create(lv_scr_act());
    lv_obj_set_size(upui.progress_window, LV_PCT(80), LV_PCT(80));
    lv_obj_align(upui.progress_window, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(upui.progress_window, UI_COLOR_BG, 0);
    lv_obj_set_style_border_width(upui.progress_window, 0, 0);
    lv_obj_set_style_radius(upui.progress_window, 10, 0);
    lv_obj_clear_flag(upui.progress_window, LV_OBJ_FLAG_SCROLLABLE);

    // 创建标题标签
    lv_obj_t* title_label = lv_label_create(upui.progress_window);
    lv_label_set_text(title_label, "System Upgrade");
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(title_label, UI_COLOR_PRIMARY, 0);
    lv_obj_align(title_label, LV_ALIGN_TOP_MID, 0, 20);

    // 创建状态标签
    upui.status_label = lv_label_create(upui.progress_window);
    lv_label_set_text(upui.status_label, "Preparing for an upgrade...");
    lv_obj_set_style_text_font(upui.status_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(upui.status_label, UI_COLOR_TEXT_WHITE, 0);
    lv_obj_set_width(upui.status_label, LV_PCT(80));
    lv_obj_align(upui.status_label, LV_ALIGN_TOP_MID, 0, 100);
    lv_label_set_long_mode(upui.status_label, LV_LABEL_LONG_WRAP);

    // 创建警告标签
    upui.warning_label = lv_label_create(upui.progress_window);
    lv_label_set_text(upui.warning_label, "Do not cut off the power or remove the SD card during the upgrade process");
    lv_obj_set_style_text_font(upui.warning_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(upui.warning_label, UI_COLOR_WARNING, 0);
    lv_obj_set_width(upui.warning_label, LV_PCT(80));
    lv_obj_align(upui.warning_label, LV_ALIGN_TOP_MID, 0, 200);
    lv_label_set_long_mode(upui.warning_label, LV_LABEL_LONG_WRAP);

    // 创建进度条 - 禁用动画避免冲突
    upui.progress_bar = lv_bar_create(upui.progress_window);
    lv_obj_set_size(upui.progress_bar, LV_PCT(80), 30);
    lv_obj_align(upui.progress_bar, LV_ALIGN_TOP_MID, 0, 350);
    lv_bar_set_value(upui.progress_bar, 0, LV_ANIM_OFF);                        // 关键：禁用动画
    lv_obj_set_style_bg_opa(upui.progress_bar, LV_OPA_100, 0);
    lv_obj_set_style_bg_opa(upui.progress_bar, LV_OPA_100, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(upui.progress_bar, lv_color_hex(0x444444), 0);
    lv_obj_set_style_bg_color(upui.progress_bar, UI_COLOR_PRIMARY, LV_PART_INDICATOR);
    lv_obj_set_style_radius(upui.progress_bar, 15, 0);
    lv_obj_set_style_radius(upui.progress_bar, 15, LV_PART_INDICATOR);

    // 创建百分比标签
    upui.percent_label = lv_label_create(upui.progress_window);
    lv_label_set_text(upui.percent_label, "0%");
    lv_obj_set_style_text_font(upui.percent_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(upui.percent_label, UI_COLOR_TEXT_WHITE, 0);
    lv_obj_align_to(upui.percent_label, upui.progress_bar, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    // 创建进度描述标签
    upui.progress_label = lv_label_create(upui.progress_window);
    lv_label_set_text(upui.progress_label, "Waiting for the start...");
    lv_obj_set_style_text_font(upui.progress_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(upui.progress_label, UI_COLOR_TEXT_WHITE, 0);
    lv_obj_set_width(upui.progress_label, LV_PCT(80));
    lv_obj_align_to(upui.progress_label, upui.percent_label, LV_ALIGN_OUT_BOTTOM_MID, 0, 100);

    // 创建底部信息标签
    lv_obj_t* info_label = lv_label_create(upui.progress_window);
    lv_label_set_text(info_label, "v2026.02.05");
    lv_obj_set_style_text_font(info_label, &lv_font_montserrat_24, 0);
    lv_obj_set_style_text_color(info_label, lv_color_hex(0x888888), 0);
    lv_obj_align(info_label, LV_ALIGN_BOTTOM_MID, 0, -10);

    g_ui_ready = true;
}
