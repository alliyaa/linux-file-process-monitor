#ifndef PROCESS_MONITOR_H
#define PROCESS_MONITOR_H

#include <string>
#include <map>
#include <vector>
#include <thread>
#include <mutex>
#include <fstream>
#include <chrono>
#include <sys/types.h>

struct ProcessInfo {
    pid_t pid;
    pid_t ppid;
    std::string name;
    std::string cmdline;
    char state;
    std::chrono::system_clock::time_point timestamp;
};

class ProcessMonitor {
public:
    ProcessMonitor(const std::string& log_path);
    ~ProcessMonitor();
    
    bool initialize();
    void start();
    void stop();
    std::map<std::string, int> get_statistics();
    std::vector<ProcessInfo> get_process_list();
    
private:
    void monitor_loop();
    void scan_processes();
    bool read_process_info(pid_t pid, ProcessInfo& info);
    void detect_changes(const std::map<pid_t, ProcessInfo>& previous);
    bool is_suspicious_process(const ProcessInfo& info);
    void log_process_event(const std::string& event, const ProcessInfo& info);
    void log_event(const std::string& level, const std::string& message);
    
    std::map<pid_t, ProcessInfo> process_cache;
    std::thread monitor_thread;
    std::mutex process_mutex;
    std::mutex log_mutex;
    bool running;
    
    std::string log_file_path;
    std::ofstream log_file;
};

#endif
