// SDUpgradeManager.h - 简化版
#pragma once

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <sys/types.h>
#include <sstream>
#include <iomanip>
#include <sys/prctl.h>
#include <map>
#include <sys/inotify.h>  // 新增inotify头文件
#include <limits.h>

#define OLDFILEPATH             "/opt/work/app/carplay/runcarplay"
#define SDCARDUPGRADEFILENAME   "/mnt/extsd/runcarplay"
#define MOUNTPATH               "/mnt/extsd"
#define MOUNTDEVICE             "/dev/mmcblk0"
#define CHECKDIR                "/mnt/extsd/UpgradeBack"

extern "C" {
#include "UpgradeUI.h"
#include "fb_clear.h"
#include "../lvgl-gui/lvgl_main.h"
}

class SDUpgradeMonitor {
private:
    int inotify_fd;  // inotify文件描述符
    int mount_watch_fd;  // 监控挂载点的watch描述符
    int file_watch_fd;   // 监控文件的watch描述符
    
    bool monitoring_initialized;  // inotify监控是否已初始化
    
public:
    SDUpgradeMonitor();
    ~SDUpgradeMonitor();

    std::vector<pid_t> get_pids_by_name(const std::string& process_name);
    std::vector<pid_t> get_pids_by_cmdline(const std::string& cmdline_pattern, int match_mode);
    
    bool copy_file_with_progress(const std::string& src, const std::string& dst);
    
    // UI交互函数
    void update_progress(int percent, const std::string& message);
    void show_message(const std::string& title, const std::string& message, bool error = false);
    
    // 计算文件的MD5值
    std::string calculate_md5(const std::string& file_path);

    // 验证升级结果
    bool verify_upgrade();

    // 校验文件版本
    bool check_files(void);

    // 检查目标分区可用空间
    bool check_jffs2_available_space(const std::string& path, off_t uncompressed_size);

    // 获取文件大小
    off_t get_file_size(const std::string& filepath);

    // 杀进程
    void kill_process(const std::string& process_name);

    // SD卡升级文件升级主流程
    void sdcard_upfile_upgrade(void);

    // 检测TF卡是否挂载
    bool is_tfcard_mounted(void);
    // 检测SD卡内是否有升级文件
    bool check_target_file(const char *file_path);

    // 初始化inotify监控
    bool init_inotify_monitor(void);
    // 处理inotify事件
    void handle_inotify_events(void);
    // 循环检测升级任务
    void monitor_loop(void);
    // 程序入口
    void start_sd_upgrade_monitor(void);

    // 安全升级检查函数（避免物理拔卡触发）
    bool safe_upgrade_check(void);

};

// 启动SD卡监控的独立函数
void start_sd_upgrade_monitor();

bool clear_fb0_all(void);