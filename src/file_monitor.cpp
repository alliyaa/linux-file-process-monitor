#include "file_monitor.h"
#include <sys/inotify.h>
#include <unistd.h>
#include <fcntl.h>
#include <cstring>
#include <iostream>
#include <sstream>
#include <chrono>
#include <iomanip>

#define EVENT_SIZE (sizeof(struct inotify_event))
#define EVENT_BUF_LEN (1024 * (EVENT_SIZE + 16))

FileMonitor::FileMonitor(const std::string& log_path) 
    : log_file_path(log_path), inotify_fd(-1), running(false) {
    log_file.open(log_file_path, std::ios::app);
    if (!log_file.is_open()) {
        throw std::runtime_error("Failed to open log file: " + log_file_path);
    }
}

FileMonitor::~FileMonitor() {
    stop();
    if (log_file.is_open()) {
        log_file.close();
    }
    if (inotify_fd != -1) {
        close(inotify_fd);
    }
}

bool FileMonitor::initialize() {
    inotify_fd = inotify_init1(IN_NONBLOCK);
    if (inotify_fd < 0) {
        log_event("ERROR", "Failed to initialize inotify");
        return false;
    }
    log_event("INFO", "File monitor initialized successfully");
    return true;
}

bool FileMonitor::add_watch(const std::string& path) {
    uint32_t mask = IN_CREATE | IN_DELETE | IN_MODIFY | IN_MOVED_FROM | 
                    IN_MOVED_TO | IN_ACCESS | IN_OPEN | IN_CLOSE_WRITE;
    
    int wd = inotify_add_watch(inotify_fd, path.c_str(), mask);
    if (wd < 0) {
        log_event("ERROR", "Failed to add watch for: " + path);
        return false;
    }
    
    std::lock_guard<std::mutex> lock(watch_mutex);
    watch_descriptors[wd] = path;
    log_event("INFO", "Added watch for: " + path);
    return true;
}

void FileMonitor::start() {
    if (running) {
        return;
    }
    
    running = true;
    monitor_thread = std::thread(&FileMonitor::monitor_loop, this);
    log_event("INFO", "File monitoring started");
}

void FileMonitor::stop() {
    if (!running) {
        return;
    }
    
    running = false;
    if (monitor_thread.joinable()) {
        monitor_thread.join();
    }
    log_event("INFO", "File monitoring stopped");
}

void FileMonitor::monitor_loop() {
    char buffer[EVENT_BUF_LEN];
    
    while (running) {
        int length = read(inotify_fd, buffer, EVENT_BUF_LEN);
        
        if (length < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                continue;
            }
            log_event("ERROR", "Error reading inotify events");
            break;
        }
        
        int i = 0;
        while (i < length) {
            struct inotify_event *event = (struct inotify_event*)&buffer[i];
            process_event(event);
            i += EVENT_SIZE + event->len;
        }
    }
}

void FileMonitor::process_event(struct inotify_event *event) {
    std::lock_guard<std::mutex> lock(watch_mutex);
    
    auto it = watch_descriptors.find(event->wd);
    if (it == watch_descriptors.end()) {
        return;
    }
    
    std::string path = it->second;
    std::string filename = event->len > 0 ? event->name : "";
    std::string full_path = filename.empty() ? path : path + "/" + filename;
    
    std::string event_type;
    if (event->mask & IN_CREATE) event_type = "CREATE";
    else if (event->mask & IN_DELETE) event_type = "DELETE";
    else if (event->mask & IN_MODIFY) event_type = "MODIFY";
    else if (event->mask & IN_MOVED_FROM) event_type = "MOVED_FROM";
    else if (event->mask & IN_MOVED_TO) event_type = "MOVED_TO";
    else if (event->mask & IN_ACCESS) event_type = "ACCESS";
    else if (event->mask & IN_OPEN) event_type = "OPEN";
    else if (event->mask & IN_CLOSE_WRITE) event_type = "CLOSE_WRITE";
    else event_type = "UNKNOWN";
    
    log_event("FILE_EVENT", event_type + " - " + full_path);
    
    if (is_suspicious_event(event_type, full_path)) {
        log_event("ALERT", "Suspicious activity detected: " + event_type + " on " + full_path);
    }
}

bool FileMonitor::is_suspicious_event(const std::string& event_type, 
                                      const std::string& path) {
    if (event_type == "DELETE" && path.find("/etc/") != std::string::npos) {
        return true;
    }
    
    if ((event_type == "MODIFY" || event_type == "CREATE") && 
        (path.find("passwd") != std::string::npos || 
         path.find("shadow") != std::string::npos)) {
        return true;
    }
    
    if (event_type == "CREATE" && path.find("/tmp/") != std::string::npos &&
        (path.find(".sh") != std::string::npos || path.find(".so") != std::string::npos)) {
        return true;
    }
    
    return false;
}

void FileMonitor::log_event(const std::string& level, const std::string& message) {
    std::lock_guard<std::mutex> lock(log_mutex);
    
    auto now = std::chrono::system_clock::now();
    auto time_t_now = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << "[" << std::put_time(std::localtime(&time_t_now), "%Y-%m-%d %H:%M:%S")
       << "] [" << level << "] " << message << std::endl;
    
    log_file << ss.str();
    log_file.flush();
    
    std::cout << ss.str();
}

std::map<std::string, int> FileMonitor::get_statistics() {
    std::lock_guard<std::mutex> lock(watch_mutex);
    
    std::map<std::string, int> stats;
    stats["active_watches"] = watch_descriptors.size();
    return stats;
}
