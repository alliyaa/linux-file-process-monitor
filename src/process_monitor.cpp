#include "process_monitor.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

ProcessMonitor::ProcessMonitor(const std::string& log_path)
    : log_file_path(log_path), running(false) {
    log_file.open(log_file_path, std::ios::app);
    if (!log_file.is_open()) {
        throw std::runtime_error("Failed to open log file: " + log_path);
    }
}

ProcessMonitor::~ProcessMonitor() {
    stop();
    if (log_file.is_open()) {
        log_file.close();
    }
}

bool ProcessMonitor::initialize() {
    scan_processes();
    log_event("INFO", "Process monitor initialized with " + 
              std::to_string(process_cache.size()) + " processes");
    return true;
}

void ProcessMonitor::start() {
    if (running) {
        return;
    }
    
    running = true;
    monitor_thread = std::thread(&ProcessMonitor::monitor_loop, this);
    log_event("INFO", "Process monitoring started");
}

void ProcessMonitor::stop() {
    if (!running) {
        return;
    }
    
    running = false;
    if (monitor_thread.joinable()) {
        monitor_thread.join();
    }
    log_event("INFO", "Process monitoring stopped");
}

void ProcessMonitor::monitor_loop() {
    while (running) {
        std::map<pid_t, ProcessInfo> current_processes;
        scan_processes();
        
        {
            std::lock_guard<std::mutex> lock(process_mutex);
            current_processes = process_cache;
        }
        
        detect_changes(current_processes);
        
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
}

void ProcessMonitor::scan_processes() {
    DIR* proc_dir = opendir("/proc");
    if (!proc_dir) {
        log_event("ERROR", "Failed to open /proc directory");
        return;
    }
    
    std::map<pid_t, ProcessInfo> new_cache;
    struct dirent* entry;
    
    while ((entry = readdir(proc_dir)) != nullptr) {
        if (entry->d_type != DT_DIR) {
            continue;
        }
        
        pid_t pid = atoi(entry->d_name);
        if (pid <= 0) {
            continue;
        }
        
        ProcessInfo info;
        if (read_process_info(pid, info)) {
            new_cache[pid] = info;
        }
    }
    
    closedir(proc_dir);
    
    std::lock_guard<std::mutex> lock(process_mutex);
    process_cache = new_cache;
}

bool ProcessMonitor::read_process_info(pid_t pid, ProcessInfo& info) {
    info.pid = pid;
    
    std::string stat_path = "/proc/" + std::to_string(pid) + "/stat";
    std::ifstream stat_file(stat_path);
    if (!stat_file.is_open()) {
        return false;
    }
    
    std::string line;
    std::getline(stat_file, line);
    stat_file.close();
    
    std::istringstream iss(line);
    std::string token;
    int field = 0;
    
    while (iss >> token) {
        field++;
        if (field == 2) {
            info.name = token.substr(1, token.length() - 2);
        } else if (field == 3) {
            info.state = token[0];
        } else if (field == 4) {
            info.ppid = std::stoi(token);
        } else if (field == 23) {
            break;
        }
    }
    
    std::string cmdline_path = "/proc/" + std::to_string(pid) + "/cmdline";
    std::ifstream cmdline_file(cmdline_path);
    if (cmdline_file.is_open()) {
        std::getline(cmdline_file, info.cmdline, '\0');
        cmdline_file.close();
    }
    
    info.timestamp = std::chrono::system_clock::now();
    
    return true;
}

void ProcessMonitor::detect_changes(const std::map<pid_t, ProcessInfo>& previous) {
    std::lock_guard<std::mutex> lock(process_mutex);
    
    for (const auto& pair : process_cache) {
        if (previous.find(pair.first) == previous.end()) {
            log_process_event("CREATED", pair.second);
            
            if (is_suspicious_process(pair.second)) {
                log_event("ALERT", "Suspicious process detected: PID=" + 
                         std::to_string(pair.second.pid) + " Name=" + pair.second.name);
            }
        }
    }
    
    for (const auto& pair : previous) {
        if (process_cache.find(pair.first) == process_cache.end()) {
            log_process_event("TERMINATED", pair.second);
        }
    }
}

bool ProcessMonitor::is_suspicious_process(const ProcessInfo& info) {
    if (info.name.find("nc") != std::string::npos || 
        info.name.find("netcat") != std::string::npos) {
        return true;
    }
    
    if (info.cmdline.find("/tmp/") != std::string::npos) {
        return true;
    }
    
    if (info.name.find("wget") != std::string::npos || 
        info.name.find("curl") != std::string::npos) {
        if (info.cmdline.find("http") != std::string::npos) {
            return true;
        }
    }
    
    if (info.ppid == 1 && info.name.find("sh") != std::string::npos) {
        return true;
    }
    
    return false;
}

void ProcessMonitor::log_process_event(const std::string& event, const ProcessInfo& info) {
    std::stringstream ss;
    ss << event << " - PID: " << info.pid 
       << " Name: " << info.name 
       << " PPID: " << info.ppid 
       << " State: " << info.state;
    
    if (!info.cmdline.empty()) {
        ss << " CMD: " << info.cmdline;
    }
    
    log_event("PROCESS_EVENT", ss.str());
}

void ProcessMonitor::log_event(const std::string& level, const std::string& message) {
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

std::map<std::string, int> ProcessMonitor::get_statistics() {
    std::lock_guard<std::mutex> lock(process_mutex);
    
    std::map<std::string, int> stats;
    stats["total_processes"] = process_cache.size();
    
    int running = 0, sleeping = 0, zombie = 0;
    for (const auto& pair : process_cache) {
        switch (pair.second.state) {
            case 'R': running++; break;
            case 'S': sleeping++; break;
            case 'Z': zombie++; break;
        }
    }
    
    stats["running"] = running;
    stats["sleeping"] = sleeping;
    stats["zombie"] = zombie;
    
    return stats;
}

std::vector<ProcessInfo> ProcessMonitor::get_process_list() {
    std::lock_guard<std::mutex> lock(process_mutex);
    
    std::vector<ProcessInfo> processes;
    for (const auto& pair : process_cache) {
        processes.push_back(pair.second);
    }
    
    return processes;
}
