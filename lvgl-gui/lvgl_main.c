#include "lvgl/lvgl.h"
#include "lv_drivers/display/sunxifb.h"
#include <unistd.h>
#include <pthread.h>
#include <sys/time.h>
#include <stdlib.h>
#include <stdio.h>
#include "lv_drv_conf.h"
#include "lvgl_main.h"
#include "../dependencies/UpgradeUI.h"

static pthread_t threadID;
int screanWidth = 1440;
int screanHeight = 720;

int lvgl_main(int w, int h)
{
    LV_LOG_WARN("-------%s:%d-----------------\n",__func__,__LINE__);
    // g_sys_Data.current_language = LANG_CHINESE;
    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    // uint32_t rotated = LV_DISP_ROT_NONE;
    uint32_t rotated = LV_DISP_ROT_90;

    /*LittlevGL init*/
    lv_init();

    /*Linux frame buffer device init*/
    sunxifb_init(rotated);

    /*A buffer for LittlevGL to draw the screen's content*/
    static uint32_t width, height;
    sunxifb_get_sizes(&width, &height);

    static lv_color_t *buf;
    buf = (lv_color_t*) sunxifb_alloc(width * height * sizeof(lv_color_t),
            "lv_examples");

    if (buf == NULL) {
        sunxifb_exit();
        printf("malloc draw buffer fail\n");
        return 0;
    }

    /*Initialize a descriptor for the buffer*/
    static lv_disp_draw_buf_t disp_buf;
    lv_disp_draw_buf_init(&disp_buf, buf, NULL, width * height);

    /*Initialize and register a display driver*/
    disp_drv.draw_buf   = &disp_buf;
    disp_drv.flush_cb   = sunxifb_flush;
    disp_drv.hor_res    = width;
    disp_drv.ver_res    = height;
    disp_drv.rotated    = rotated;
#ifndef USE_SUNXIFB_G2D_ROTATE
    if (rotated != LV_DISP_ROT_NONE)
        disp_drv.sw_rotate = 1;
#endif
    lv_disp_drv_register(&disp_drv);

    upgrade_ui_create_progress_window();

    /*Handle LitlevGL tasks (tickless mode)*/
    while(1) {
        upgrade_ui_pump();
        lv_task_handler();
        usleep(5000);
    }

    sunxifb_free((void**) &buf, "lv_examples");
    sunxifb_exit();
    return 0;
}

/*Set in lv_conf.h as `LV_TICK_CUSTOM_SYS_TIME_EXPR`*/
uint32_t custom_tick_get(void)
{
    static uint64_t start_ms = 0;
    if(start_ms == 0) {
        struct timeval tv_start;
        gettimeofday(&tv_start, NULL);
        start_ms = (tv_start.tv_sec * 1000000 + tv_start.tv_usec) / 1000;
    }

    struct timeval tv_now;
    gettimeofday(&tv_now, NULL);
    uint64_t now_ms;
    now_ms = (tv_now.tv_sec * 1000000 + tv_now.tv_usec) / 1000;

    uint32_t time_ms = now_ms - start_ms;
    return time_ms;
}
int the_tick_to_extern(void){
    return custom_tick_get();
}

void* LvglMain(void *arg) {

    lvgl_main(screanWidth, screanHeight);  //while(1)

    return NULL;
}

int LvglService(int w, int h) {
	screanWidth = w;
	screanHeight = h;

    // lvgl_main(w, h);

	int err = pthread_create(&threadID, NULL, LvglMain, NULL);
	if(err != 0)
	{
	    printf("LvglService error!\n");
	    return 0;
	}
	return 0;
}