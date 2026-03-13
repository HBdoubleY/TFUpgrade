// fb_clear.c - 清空fb0整块显存（覆盖双缓冲）
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/fb.h>
#include "fb_clear.h"

bool clear_fb0_all(void) {
    int fd = open("/dev/fb0", O_RDWR);
    if (fd < 0) {
        perror("open /dev/fb0");
        return false;
    }

    struct fb_fix_screeninfo finfo;
    struct fb_var_screeninfo vinfo;
    if (ioctl(fd, FBIOGET_FSCREENINFO, &finfo) < 0) {
        perror("ioctl FBIOGET_FSCREENINFO");
        close(fd);
        return false;
    }
    if (ioctl(fd, FBIOGET_VSCREENINFO, &vinfo) < 0) {
        perror("ioctl FBIOGET_VSCREENINFO");
        close(fd);
        return false;
    }

    size_t page_size = (size_t)finfo.line_length * vinfo.yres;
    int pages = vinfo.yres_virtual / vinfo.yres;
    if (pages < 1) pages = 1;  // 理论上不可能，但防护

    void* fb = mmap(NULL, finfo.smem_len, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fb == MAP_FAILED) {
        perror("mmap framebuffer");
        close(fd);
        return false;
    }

    // 逐页翻到 LCD 正在扫描的页并清零每一页
    for (int p = 0; p < pages; ++p) {
        // 切换 yoffset 让 LCD 扫描第 p 页
        vinfo.yoffset = p * vinfo.yres;
        if (ioctl(fd, FBIOPAN_DISPLAY, &vinfo) < 0) {
            perror("ioctl FBIOPAN_DISPLAY");
            // 继续尝试清其他页
        }
        // 清显存中对应页
        memset((char*)fb + (size_t)p * page_size, 0x00, page_size);
        msync((char*)fb + (size_t)p * page_size, page_size, MS_SYNC);
    }

    // 复位到第一页，方便后续 LVGL 初始化
    vinfo.yoffset = 0;
    ioctl(fd, FBIOPAN_DISPLAY, &vinfo);

    munmap(fb, finfo.smem_len);
    close(fd);
    return true;
}