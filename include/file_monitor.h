#ifndef FILE_MONITOR_H
#define FILE_MONITOR_H

#include <string>
#include <map>
#include <thread>
#include <mutex>
#include <fstream>

class FileMonitor {
public:
    FileMonitor(const std::string& log_path);
    ~FileMonitor();
    
    bool initialize();
    bool add_watch(const std::string& path);
    void start();
    void stop();
    std::map<std::string, int> get_statistics();
    
private:
    void monitor_loop();
    void process_event(struct inotify_event *event);
    bool is_suspicious_event(const std::string& event_type, const std::string& path);
    void log_event(const std::string& level, const std::string& message);
    
    int inotify_fd;
    std::map<int, std::string> watch_descriptors;
    std::thread monitor_thread;
    std::mutex watch_mutex;
    std::mutex log_mutex;
    bool running;
    
    std::string log_file_path;
    std::ofstream log_file;
};

#endif
