#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/sunxifb.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <stdlib.h>
#include <stdio.h>
#include "lv_drv_conf.h"
#include "lvgl_main.h"
#include <pthread.h>
#include "../dependencies/UpgradeUI.h"

// #include "lv_sdcard_widgets.h"
///////////////////////////////////
// #include <utils/plat_log.h>
// #include <sys/stat.h>
// #include <hwdisplay.h>
// #include <confparser.h>
// #include <mpi_sys.h>
// #include <mpi_vo.h>
// #include <mpi_vdec.h>
// #include <mm_comm_sys.h>
// #include <mm_comm_video.h>
// #include <mm_comm_vo.h>
// #include <tsemaphore.h>
// #include <fcntl.h>
// #include "lv_conf_internal.h"
//#include "lv_fs_posix.h"  // 需要包含这个头文件
///////////////////////////////////
static pthread_t threadID;
int screanWidth = 1440;
int screanHeight = 720;

static void bt_status_check_timer(lv_timer_t *timer) {
    // printf("xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx11111111111111111111111111111111\n");
    // if(bt_state != get_BT_connect_state()){
    //     bt_state = get_BT_connect_state();
    //     printf("#####the bt connected state is change:state:%d,%s", bt_state,get_phone_name());
    //     if(bt_state){
    //         // if(lv_obj_is_valid(guider_ui.screen_SET_label_connect)){
    //         // lv_label_set_text(guider_ui.screen_SET_label_connect,get_phone_name());
    //         // lv_obj_invalidate(guider_ui.screen_SET_label_connect);
    //     } 
    //     }else{
    //         // if(lv_obj_is_valid(guider_ui.screen_SET_label_connect)){
    //         // lv_label_set_text(guider_ui.screen_SET_label_connect,"disconnect");
    //         // lv_obj_invalidate(guider_ui.screen_SET_label_connect);
    //         // } 
    //     }
    // }
}

void lv_touch_feedback_cb(lv_indev_drv_t * drv, uint8_t event){
    // printf("-----%s--------%d-----\n",__func__,__LINE__);
    lv_point_t point;
    lv_obj_t* current_screen = lv_scr_act();
    // LinkType type;
    // if(current_screen == guider_ui.screen_androidAuto){
    //     type = LINK_TYPE_ANDROIDAUTO;
    // }else if(current_screen == guider_ui.screen_carPlay){
    //     type = LINK_TYPE_CARPLAY;
    // }else{
    //     return;
    // }
    // if(g_sys_Data.linktype != LINK_TYPE_CARPLAY && g_sys_Data.linktype != LINK_TYPE_ANDROIDAUTO){
    //     printf("######------linktype-----%d-------------\n",g_sys_Data.linktype);
    //     return;
    // }
    switch (event){
    case LV_EVENT_PRESSED:    
    case LV_EVENT_PRESSING:
        /* code */
	    lv_indev_get_point(lv_indev_get_act(), &point);
    	// request_link_touchevent(type,true,point.x,point.y);
	    printf("###### down-------screen touch point---x:%d----y:%d\n",point.x,point.y);
        break;
    case LV_EVENT_RELEASED:
    	lv_indev_get_point(lv_indev_get_act(), &point);
        // request_link_touchevent(type,false,point.x,point.y);
        printf("######  up-------screen touch point---x:%d----y:%d\n",point.x,point.y);	    
        break;
    default:
        break;
    }
}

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

    evdev_init();
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);                /*Basic initialization*/
    indev_drv.type =LV_INDEV_TYPE_POINTER;        /*See below.*/
    indev_drv.read_cb = evdev_read;               /*See below.*/
    indev_drv.feedback_cb = lv_touch_feedback_cb;
    /*Register the driver in LVGL and save the created input device object*/
    lv_indev_t * evdev_indev = lv_indev_drv_register(&indev_drv);


//////////////////////////////////////    
    // upgrade_ui_init();
    upgrade_ui_create_progress_window();
/////////////////////////////////////

    // lv_timer_create(bt_status_check_timer, 500, NULL);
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