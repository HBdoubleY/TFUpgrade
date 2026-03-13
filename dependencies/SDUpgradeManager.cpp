// SDUpgradeManager.cpp - 关键修改部分
#include "SDUpgradeManager.h"
#include <sys/sysinfo.h>
#include <fstream>
#include <sstream>
#include <memory>
#include <functional>
#include <regex>
#include <sys/reboot.h>
#include <sys/inotify.h>
#include <poll.h>


SDUpgradeMonitor::SDUpgradeMonitor() : 
    inotify_fd(-1),
    mount_watch_fd(-1),
    file_watch_fd(-1),
    monitoring_initialized(false) {
}

SDUpgradeMonitor::~SDUpgradeMonitor() {
    // 清理inotify资源
    if (file_watch_fd >= 0) {
        inotify_rm_watch(inotify_fd, file_watch_fd);
    }
    if (mount_watch_fd >= 0) {
        inotify_rm_watch(inotify_fd, mount_watch_fd);
    }
    if (inotify_fd >= 0) {
        close(inotify_fd);
    }
}
#if 0
/**
 * @brief 初始化inotify监控
 */
bool SDUpgradeMonitor::init_inotify_monitor(void) {
    // 创建inotify实例
    inotify_fd = inotify_init1(IN_NONBLOCK);
    if (inotify_fd < 0) {
        std::cerr << "Failed to initialize inotify: " << strerror(errno) << std::endl;
        return false;
    }
    
    // 首先检查目录是否存在
    if (access(MOUNTPATH, F_OK) == 0) {
        // 监控挂载点目录的创建、删除、移动事件
        mount_watch_fd = inotify_add_watch(inotify_fd, MOUNTPATH, 
                                         IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM);
        if (mount_watch_fd < 0) {
            std::cerr << "Failed to add watch for mount point: " << strerror(errno) << std::endl;
        }
        
        // 如果目录存在，直接尝试监控文件
        if (check_target_file(SDCARDUPGRADEFILENAME)) {
            file_watch_fd = inotify_add_watch(inotify_fd, SDCARDUPGRADEFILENAME,
                                            IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);
            if (file_watch_fd < 0) {
                std::cerr << "Failed to add watch for upgrade file: " << strerror(errno) << std::endl;
            } else {
                std::cout << "Monitoring upgrade file: " << SDCARDUPGRADEFILENAME << std::endl;
            }
        }
    }
    
    monitoring_initialized = true;
    return true;
}
#else
bool SDUpgradeMonitor::init_inotify_monitor(void) {
    // 创建inotify实例
    inotify_fd = inotify_init1(IN_NONBLOCK);
    if (inotify_fd < 0) {
        std::cerr << "Failed to initialize inotify: " << strerror(errno) << std::endl;
        return false;
    }
    
    // 首先检查目录是否存在
    if (access(MOUNTPATH, F_OK) == 0) {
        // 监控挂载点目录的创建、删除、移动事件
        mount_watch_fd = inotify_add_watch(inotify_fd, MOUNTPATH, 
                                         IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM);
        if (mount_watch_fd < 0) {
            std::cerr << "Failed to add watch for mount point: " << strerror(errno) << std::endl;
        }
        
        // 如果目录存在，直接尝试监控文件
        if (check_target_file(SDCARDUPGRADEFILENAME)) {
            file_watch_fd = inotify_add_watch(inotify_fd, SDCARDUPGRADEFILENAME,
                                            IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);
            if (file_watch_fd < 0) {
                std::cerr << "Failed to add watch for upgrade file: " << strerror(errno) << std::endl;
            } else {
                std::cout << "Monitoring upgrade file: " << SDCARDUPGRADEFILENAME << std::endl;
            }
        }
    } else {
        // 如果目录不存在，监控父目录
        std::string parent_dir = MOUNTPATH;
        size_t pos = parent_dir.find_last_of('/');
        if (pos != std::string::npos) {
            parent_dir = parent_dir.substr(0, pos);
            if (!parent_dir.empty()) {
                mount_watch_fd = inotify_add_watch(inotify_fd, parent_dir.c_str(),
                                                 IN_CREATE | IN_DELETE | IN_MOVED_TO | IN_MOVED_FROM);
            }
        }
    }
    
    monitoring_initialized = true;
    return true;
}
#endif
/**
 * @brief 处理inotify事件
 */
void SDUpgradeMonitor::handle_inotify_events(void) {
    char buffer[4096] __attribute__ ((aligned(__alignof__(struct inotify_event))));
    
    // 非阻塞读取事件
    ssize_t len = read(inotify_fd, buffer, sizeof(buffer));
    
    if (len < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "Error reading inotify events: " << strerror(errno) << std::endl;
        }
        return;
    }
    
    for (char *ptr = buffer; ptr < buffer + len; ) {
        struct inotify_event *event = (struct inotify_event *)ptr;
        
        // 处理挂载点目录事件
        if (event->wd == mount_watch_fd) {
            if (event->mask & IN_CREATE || event->mask & IN_MOVED_TO) {
                // 检查是否是升级文件
                if (event->len > 0 && strcmp(event->name, "runcarplay") == 0) {
                    std::cout << "Upgrade file created/moved to mount point" << std::endl;
                    
                    // 等待一小段时间确保文件完全写入
                    usleep(500000); // 500ms
                    
                    // 安全检查后再触发升级
                    if (safe_upgrade_check()) {
                        sdcard_upfile_upgrade();
                    }
                }
            } else if (event->mask & IN_DELETE || event->mask & IN_MOVED_FROM) {
                if (event->len > 0 && strcmp(event->name, "runcarplay") == 0) {
                    std::cout << "Upgrade file removed from mount point" << std::endl;
                    // 文件被删除，移除文件监控
                    if (file_watch_fd >= 0) {
                        inotify_rm_watch(inotify_fd, file_watch_fd);
                        file_watch_fd = -1;
                    }
                }
            }
        }
        // 处理文件事件
        else if (event->wd == file_watch_fd) {
            if ((event->mask & IN_MODIFY) || (event->mask & IN_CLOSE_WRITE)) {
                std::cout << "Upgrade file modified/closed after write" << std::endl;
                
                // 等待一小段时间确保文件完全写入
                usleep(1000000); // 1秒
                
                // 安全检查后再触发升级
                if (safe_upgrade_check()) {
                    sdcard_upfile_upgrade();
                }
            } else if (event->mask & IN_DELETE_SELF || event->mask & IN_MOVE_SELF) {
                std::cout << "Upgrade file deleted/moved" << std::endl;
                // 文件被删除或移动，移除监控
                file_watch_fd = -1;
            }
        }
        
        ptr += sizeof(struct inotify_event) + event->len;
    }
}

/**
 * @brief 安全升级检查 - 避免物理拔卡误触发
 * @return true: 可以进行升级 false: 不能升级
 */
bool SDUpgradeMonitor::safe_upgrade_check(void) {
    // 多重验证避免物理拔卡误触发
    
    // 1. 检查挂载点是否仍然存在
    if (!is_tfcard_mounted()) {
        std::cout << "SD card not mounted, ignoring event (possible physical removal)" << std::endl;
        return false;
    }
    
    // 2. 检查文件是否存在且可访问
    if (!check_target_file(SDCARDUPGRADEFILENAME)) {
        std::cout << "Upgrade file no longer exists, ignoring event" << std::endl;
        return false;
    }
    
    // 3. 检查文件大小是否合理（大于1KB）
    struct stat st;
    if (stat(SDCARDUPGRADEFILENAME, &st) != 0) {
        std::cout << "Failed to stat upgrade file" << std::endl;
        return false;
    }
    
    if (st.st_size < 1024) {
        std::cout << "Upgrade file too small (" << st.st_size << " bytes), ignoring" << std::endl;
        return false;
    }
    
    // 4. 验证文件内容是否稳定（多次读取MD5）
    std::string md5_1 = calculate_md5(SDCARDUPGRADEFILENAME);
    usleep(200000); // 等待200ms
    std::string md5_2 = calculate_md5(SDCARDUPGRADEFILENAME);
    
    if (md5_1.empty() || md5_2.empty()) {
        std::cout << "Failed to calculate MD5, file may be in use" << std::endl;
        return false;
    }
    
    if (md5_1 != md5_2) {
        std::cout << "File MD5 not stable, still being written" << std::endl;
        return false;
    }
    
    // 5. 最终检查是否需要升级
    return check_files();
}

/**
 * @brief 通过命令行参数匹配进程PID
 */
std::vector<pid_t> SDUpgradeMonitor::get_pids_by_cmdline(
    const std::string& cmdline_pattern, 
    int match_mode) 
{
    std::vector<pid_t> pids;
    DIR* proc_dir = opendir("/proc");
    
    if (!proc_dir) {
        std::cerr << "无法打开/proc目录" << std::endl;
        return pids;
    }
    
    struct dirent* entry;
    while ((entry = readdir(proc_dir)) != nullptr) {
        if (entry->d_type == DT_DIR && isdigit(entry->d_name[0])) {
            pid_t pid = atoi(entry->d_name);
            
            std::string cmdline_path = std::string("/proc/") + entry->d_name + "/cmdline";
            std::ifstream cmdline_file(cmdline_path, std::ios::binary);
            
            if (cmdline_file) {
                std::ostringstream ss;
                ss << cmdline_file.rdbuf();
                std::string cmdline_content = ss.str();
                
                if (cmdline_content.empty()) {
                    continue;
                }
                
                std::replace(cmdline_content.begin(), cmdline_content.end(), '\0', ' ');
                
                size_t start = cmdline_content.find_first_not_of(" ");
                size_t end = cmdline_content.find_last_not_of(" ");
                if (start != std::string::npos && end != std::string::npos) {
                    cmdline_content = cmdline_content.substr(start, end - start + 1);
                } else {
                    cmdline_content.clear();
                }
                
                bool match = false;
                
                switch (match_mode) {
                    case 0:  // 包含子串
                        if (cmdline_content.find(cmdline_pattern) != std::string::npos) {
                            match = true;
                        }
                        break;
                        
                    case 1:  // 完全匹配
                        if (cmdline_content == cmdline_pattern) {
                            match = true;
                        }
                        break;
#if 0
                    case 2:  // 正则匹配
                        #if __cplusplus >= 201103L
                        try {
                            std::regex pattern(cmdline_pattern);
                            if (std::regex_search(cmdline_content, pattern)) {
                                match = true;
                            }
                        } catch (const std::regex_error& e) {
                            std::cerr << "正则表达式错误: " << e.what() << std::endl;
                        }
                        #endif
                        break;
#endif
                    default:
                        break;
                }
                
                if (match) {
                    pids.push_back(pid);
                }
            }
        }
    }
    
    closedir(proc_dir);
    return pids;
}

void SDUpgradeMonitor::kill_process(const std::string& process_name) {
    std::cout << "Attempting to kill process: " << process_name << std::endl;

    std::vector<pid_t> pids = get_pids_by_cmdline(process_name, 0);
    if (pids.empty()) {
        std::cout << "No running process found: " << process_name << std::endl;
        return;
    }
    
    for (pid_t pid : pids) {
        if (pid == getpid()) {
            std::cout << "Skipping self (PID: " << pid << ")" << std::endl;
            continue;
        }
        
        std::cout << "Killing " << process_name << " (PID: " << pid << ")" << std::endl;
        
        if (kill(pid, SIGKILL) == 0) {
            std::cout << "Sent SIGKILL to PID " << pid << std::endl;
        }
        
        for (int i = 0; i < 10; i++) {
            if (kill(pid, 0) != 0) {
                std::cout << "Process " << pid << " terminated gracefully" << std::endl;
                break;
            }
            usleep(100000);
        }
        
        if (kill(pid, 0) == 0) {
            std::cout << "Process " << pid << " still alive, sending SIGKILL" << std::endl;
            kill(pid, SIGKILL);
            usleep(50000);
        }
    }
}

std::string SDUpgradeMonitor::calculate_md5(const std::string& file_path) {
    std::string cmd = "md5sum \"" + file_path + "\" 2>/dev/null | cut -d' ' -f1";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    
    char buffer[128];
    std::string result = "";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        result += buffer;
    }
    pclose(pipe);
    
    // 移除换行符
    if (!result.empty() && result[result.length()-1] == '\n') {
        result.erase(result.length()-1);
    }
    
    return result;
}

bool SDUpgradeMonitor::check_files(void) {
    if (!is_tfcard_mounted() && !check_target_file(SDCARDUPGRADEFILENAME)) {
        std::cout << "Cannot check up file" << std::endl;
        return false;
    }

    // 创建备份目录
    mkdir(CHECKDIR, 0755);

    std::string old_md5 = calculate_md5(OLDFILEPATH);
    std::string new_md5 = calculate_md5(SDCARDUPGRADEFILENAME);

    if (old_md5 == new_md5) {
        return false;
    }
    
    // 将MD5保存到文件
    std::string new_md5_path = CHECKDIR;
                new_md5_path += "/runcarplay_new.md5";
    std::ofstream md5_file(new_md5_path);
    if (md5_file) {
        md5_file << new_md5 << std::endl;
        md5_file.close();
    }
    return true;
}

bool SDUpgradeMonitor::verify_upgrade() {
    std::string before_upgrade_md5_file = CHECKDIR;
                before_upgrade_md5_file += "/runcarplay_new.md5";
    std::ifstream md5_file(before_upgrade_md5_file);
    std::string before_upgrade_md5;
    if (md5_file) {
        std::getline(md5_file, before_upgrade_md5);
        md5_file.close();
    } else {
        std::cout << "Cannot read expected MD5 from backup" << std::endl;
        return false;
    }

    std::string after_upgrade_md5 = calculate_md5(OLDFILEPATH);

    return (after_upgrade_md5 == before_upgrade_md5);
}

void SDUpgradeMonitor::update_progress(int percent, const std::string& message) {
    std::cout << "Progress: " << percent << "% - " << message << std::endl;
    upgrade_ui_update_progress(percent, message.c_str());
}

void SDUpgradeMonitor::show_message(const std::string& title, const std::string& message, bool error) {
    std::cout << title << ": " << message << std::endl;
    upgrade_ui_show_message(title.c_str(), message.c_str(), error);
}

bool SDUpgradeMonitor::copy_file_with_progress(const std::string& src, const std::string& dst) {
    std::cout << "Copying from " << src << " to " << dst << std::endl;

    update_progress(0, "Preparing to copy file...");

    int src_fd = open(src.c_str(), O_RDONLY);
    if (src_fd < 0) {
        std::cout << "Failed to open source file: " << strerror(errno) << std::endl;
        update_progress(0, "Failed to open the source file");
        return false;
    }

    struct stat st;
    if (fstat(src_fd, &st) < 0) {
        std::cout << "Failed to get file size: " << strerror(errno) << std::endl;
        close(src_fd);
        update_progress(0, "Failed to obtain the file size");
        return false;
    }
    
    off_t total_size = st.st_size;
    off_t copied_size = 0;
    
    std::cout << "File size: " << total_size << " bytes" << std::endl;
    update_progress(0, "Start copying files...");
    
    std::string dir = dst.substr(0, dst.find_last_of('/'));
    mkdir(dir.c_str(), 0755);
    
    int dst_fd = open(dst.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (dst_fd < 0) {
        std::cout << "Failed to create destination file: " << strerror(errno) << std::endl;
        close(src_fd);
        update_progress(0, "Failed to create the target file");
        return false;
    }
    
    char buffer[131072];
    ssize_t bytes_read;
    
    long last_reported_progress = -1;

    while ((bytes_read = read(src_fd, buffer, sizeof(buffer))) > 0) {
        ssize_t total_written = 0;
        while (total_written < bytes_read) {
            ssize_t bytes_written = write(dst_fd, buffer + total_written, bytes_read - total_written);
            if (bytes_written < 0) {
                if (errno == EINTR) {
                    continue;
                }
                std::cout << "Write error: " << strerror(errno) << std::endl;
                close(src_fd);
                close(dst_fd);
                update_progress(0, "Failed to write to the file");
                return false;
            }
            if (bytes_written == 0) {
                std::cout << "Write returned 0 (unexpected)" << std::endl;
                close(src_fd);
                close(dst_fd);
                update_progress(0, "Failed to write to the file");
                return false;
            }
            total_written += bytes_written;
        }

        copied_size += bytes_read;
        int progress = (copied_size * 100) / total_size;

        if (progress != last_reported_progress) {
            last_reported_progress = progress;
            update_progress(progress, "The file is being upgrade...");
        }
    }
    
    close(src_fd);
    close(dst_fd);
    
    if (bytes_read < 0) {
        std::cout << "Read error: " << strerror(errno) << std::endl;
        update_progress(0, "Failed to read the file");
        return false;
    }
    
    chmod(dst.c_str(), 0755);
    
    struct stat dst_st;
    if (stat(dst.c_str(), &dst_st) == 0 && dst_st.st_size == total_size) {
        std::cout << "File copied successfully, size verified" << std::endl;
        update_progress(100, "File copy completed");
        return true;
    } else {
        std::cout << "File size mismatch after copy" << std::endl;
        update_progress(0, "File size verification failed");
        return false;
    }
}

void SDUpgradeMonitor::sdcard_upfile_upgrade(void) {
    // 先校验文件，只有版本不同才继续升级
    if (!check_files()) {
        return;
    }

    std::cout << "=== STARTING sdcard_upfile_upgrade() PROCESS ===" << std::endl;
    std::cout << "SDCARD UPGRADE FILE FOUND - STARTING UPGRADE" << std::endl;

    // 屏幕亮度调低
    system("echo setbl> /sys/kernel/debug/dispdbg/command; echo lcd0 > /sys/kernel/debug/dispdbg/name; echo 255 > /sys/kernel/debug/dispdbg/param; echo 1 > /sys/kernel/debug/dispdbg/start");
    // 熄屏
    // system("echo disp0 > /sys/kernel/debug/dispdbg/name; echo blank > /sys/kernel/debug/dispdbg/command; echo 1 > /sys/kernel/debug/dispdbg/param; echo 1 > /sys/kernel/debug/dispdbg/start");
    
    // 1. 先创建"不要重启"的标志文件 避免run.config脚本执行重启
    std::ofstream flagfile("/tmp/disable_reboot.flag");
    flagfile << "disable" << std::endl;
    flagfile.close();
    // 2. 需要关闭的相关进程表
    std::vector<std::string> processes_to_kill = {
        "/opt/work/app/run.config", 
        "/opt/work/app/carplay/gocsdk", 
        "runcarplay"
    };
    // 3. 停止相关进程
    std::cout << "Stopping related processes..." << std::endl;
    for (const auto& proc_name : processes_to_kill) {
        kill_process(proc_name);
    }

    // 清空LCD物理屏的物理缓冲区BUFF
    // clear_fb0_all();

    // 4. 启动UI线程
    sleep(2);
    LvglService(1440, 720);

    for (int i = 0; i < 200; i++) {
        if (upgrade_ui_is_ready()) {
            break;
        }
        usleep(10000);
    }

    // 5. 开始升级流程
    update_progress(0, "Start upgrade process...");

    // 亮屏
    // system("echo disp0 > /sys/kernel/debug/dispdbg/name; echo blank > /sys/kernel/debug/dispdbg/command; echo 0 > /sys/kernel/debug/dispdbg/param; echo 1 > /sys/kernel/debug/dispdbg/start");
    sleep(1);
    // 恢复背光亮度   
    system("echo setbl> /sys/kernel/debug/dispdbg/command; echo lcd0 > /sys/kernel/debug/dispdbg/name; echo 0 > /sys/kernel/debug/dispdbg/param; echo 1 > /sys/kernel/debug/dispdbg/start");

    
    // 6. 删除旧文件
    update_progress(0, "Delet old file...");
    std::string old_file = OLDFILEPATH;
    std::cout << "Removing old file: " << old_file << std::endl;
    if (unlink(old_file.c_str()) == 0) {
        std::cout << "Old file removed successfully" << std::endl;
    }
    sync();
    sleep(1);

    // 7. 复制新文件
    update_progress(0, "The upgrade files are being copied...");
    std::string src_file = SDCARDUPGRADEFILENAME;
    std::string dst_file = OLDFILEPATH;

    if (copy_file_with_progress(src_file, dst_file)) {
        update_progress(100, "File copy completed, verifying now...");
        // 8. 验证升级
        if (verify_upgrade()) {
            std::cout << "=== UPGRADE SUCCESSFULLY ===" << std::endl;
            update_progress(100, "Upgrade successful");
            sleep(1);
            show_message("Upgrade successful", "Upgrade completed, please wait for the device to restart", false);
        } else {
            std::cout << "=== UPGRADE VERIFICATION FAILED ===" << std::endl;
            update_progress(0, "Upgrade verification failed");
            sleep(1);
            show_message("Upgrade failed", "File verification failed, please check the file and reboot device", true);
        }
    } else {
        std::cout << "=== UPGRADE FAILED ===" << std::endl;
        update_progress(0, "Upgrade copy failed");
        sleep(1);
        show_message("Upgrade failed", "File verification failed, please check the file and reboot device", true);
    }

    sync();
    sleep(2);
    std::cout << "REBOOTING SYSTEM..." << std::endl;
    reboot(RB_AUTOBOOT);
}

bool SDUpgradeMonitor::is_tfcard_mounted(void) {
    FILE *fp = NULL;
    char line[256];
    bool ret = false;
    
    fp = fopen("/proc/mounts", "r");
    if (!fp) {
        return false;
    }
    
    while (fgets(line, sizeof(line), fp)) {
        char device[128], mount_point[128];
        if (sscanf(line, "%127s %127s", device, mount_point) == 2) {
            if (strcmp(mount_point, MOUNTPATH) == 0) {
                ret = true;
                break;
            }
        }
    }
    fclose(fp);
    return ret;
}

bool SDUpgradeMonitor::check_target_file(const char *file_path) {
    struct stat buffer;
    bool exists = (stat(file_path, &buffer) == 0);
    return exists;
}

#if 0
void SDUpgradeMonitor::monitor_loop(void) {
    // 升级信息进程启动进程打印
    std::cout << "==========================================" << std::endl;
    std::cout << "SD Upgrade Monitor Started (inotify mode)" << std::endl;
    std::cout << "Monitor PID: " << getpid() << std::endl;
    std::cout << "Process Name: XbsHyUpgrade" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // 初始化inotify监控
    if (!init_inotify_monitor()) {
        std::cerr << "Failed to initialize inotify, falling back to polling mode" << std::endl;
        // 降级为轮询模式
        while (true) {
            if (is_tfcard_mounted() && check_target_file(SDCARDUPGRADEFILENAME)) {
                if (safe_upgrade_check()) {
                    sdcard_upfile_upgrade();
                }
            }
            sleep(1);
        }
    }
    
    struct pollfd fds[1];
    fds[0].fd = inotify_fd;
    fds[0].events = POLLIN;
    
    std::cout << "Inotify monitor initialized successfully" << std::endl;
    std::cout << "Waiting for upgrade file events..." << std::endl;
    
    while (true) {
        // 等待inotify事件，超时时间为1秒（用于定期检查挂载状态）
        int poll_count = poll(fds, 1, 1000);
        
        if (poll_count < 0) {
            std::cerr << "Poll error: " << strerror(errno) << std::endl;
            sleep(1);
            continue;
        }
        
        if (poll_count == 0) {
            // 超时，检查挂载状态是否需要更新监控
            static bool last_mount_state = false;
            bool current_mount_state = is_tfcard_mounted();
            
            if (last_mount_state != current_mount_state) {
                std::cout << "Mount state changed: " << last_mount_state 
                         << " -> " << current_mount_state << std::endl;
                
                // 重新初始化监控
                if (file_watch_fd >= 0) {
                    inotify_rm_watch(inotify_fd, file_watch_fd);
                    file_watch_fd = -1;
                }
                
                if (current_mount_state) {
                    // 挂载点存在，重新添加文件监控
                    if (check_target_file(SDCARDUPGRADEFILENAME)) {
                        file_watch_fd = inotify_add_watch(inotify_fd, SDCARDUPGRADEFILENAME,
                                                        IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);
                        if (file_watch_fd >= 0) {
                            std::cout << "Re-monitored upgrade file" << std::endl;
                        }
                    }
                }
                
                last_mount_state = current_mount_state;
            }
            continue;
        }
        
        // 有inotify事件
        if (fds[0].revents & POLLIN) {
            handle_inotify_events();
        }
    }
}
#else
// SDUpgradeManager.cpp - 修改关键部分
void SDUpgradeMonitor::monitor_loop(void) {
    // 升级信息进程启动进程打印
    std::cout << "==========================================" << std::endl;
    std::cout << "SD Upgrade Monitor Started (inotify mode)" << std::endl;
    std::cout << "Monitor PID: " << getpid() << std::endl;
    std::cout << "Process Name: XbsHyUpgrade" << std::endl;
    std::cout << "==========================================" << std::endl;
    
    // 先进行一次初始检查（处理开机时TF卡已插入的情况）
    if (is_tfcard_mounted() && check_target_file(SDCARDUPGRADEFILENAME)) {
        std::cout << "Initial check: Upgrade file exists at startup" << std::endl;
        if (safe_upgrade_check()) {
            sdcard_upfile_upgrade();
        }
    }
    
    // 初始化inotify监控
    if (!init_inotify_monitor()) {
        std::cerr << "Failed to initialize inotify, falling back to polling mode" << std::endl;
        // 降级为轮询模式
        while (true) {
            if (is_tfcard_mounted() && check_target_file(SDCARDUPGRADEFILENAME)) {
                if (safe_upgrade_check()) {
                    sdcard_upfile_upgrade();
                }
            }
            sleep(1);
        }
    }
    
    struct pollfd fds[1];
    fds[0].fd = inotify_fd;
    fds[0].events = POLLIN;
    
    std::cout << "Inotify monitor initialized successfully" << std::endl;
    std::cout << "Waiting for upgrade file events..." << std::endl;
    
    while (true) {
        // 等待inotify事件，超时时间为1秒（用于定期检查挂载状态）
        int poll_count = poll(fds, 1, 1000);
        
        if (poll_count < 0) {
            std::cerr << "Poll error: " << strerror(errno) << std::endl;
            sleep(1);
            continue;
        }
        
        if (poll_count == 0) {
            // 超时，检查挂载状态是否需要更新监控
            static bool last_mount_state = false;
            bool current_mount_state = is_tfcard_mounted();
            
            if (last_mount_state != current_mount_state) {
                std::cout << "Mount state changed: " << last_mount_state 
                         << " -> " << current_mount_state << std::endl;
                
                // 重新初始化监控
                if (file_watch_fd >= 0) {
                    inotify_rm_watch(inotify_fd, file_watch_fd);
                    file_watch_fd = -1;
                }
                
                if (current_mount_state) {
                    // 挂载点存在，重新添加文件监控
                    if (check_target_file(SDCARDUPGRADEFILENAME)) {
                        file_watch_fd = inotify_add_watch(inotify_fd, SDCARDUPGRADEFILENAME,
                                                        IN_MODIFY | IN_CLOSE_WRITE | IN_MOVE_SELF | IN_DELETE_SELF);
                        if (file_watch_fd >= 0) {
                            std::cout << "Re-monitored upgrade file" << std::endl;
                            // 挂载点刚挂载，检查是否有升级文件
                            if (safe_upgrade_check()) {
                                sdcard_upfile_upgrade();
                            }
                        }
                    }
                }
                
                last_mount_state = current_mount_state;
            }
            continue;
        }
        
        // 有inotify事件
        if (fds[0].revents & POLLIN) {
            handle_inotify_events();
        }
    }
}
#endif
// 启动SD卡监控的独立函数
void start_sd_upgrade_monitor(void) {
    prctl(PR_SET_NAME, "XbsHyUpgrade", 0, 0, 0);
    std::cout << "hyby upgrade version 2026/02/05 (inotify mode)" << std::endl;
    std::cout << "SD Upgrade Monitor started, PID: " << getpid() << std::endl;

    SDUpgradeMonitor monitor;
    monitor.monitor_loop();
}