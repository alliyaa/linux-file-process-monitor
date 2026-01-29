#include "file_monitor.h"
#include "process_monitor.h"
#include <iostream>
#include <csignal>
#include <unistd.h>
#include <atomic>

std::atomic<bool> shutdown_requested(false);

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nShutdown signal received. Stopping monitors..." << std::endl;
        shutdown_requested = true;
    }
}

void print_usage(const char* program_name) {
    std::cout << "Usage: " << program_name << " [OPTIONS]\n"
              << "Options:\n"
              << "  -d <directory>  Directory to monitor (can be specified multiple times)\n"
              << "  -l <logfile>    Log file path (default: monitor.log)\n"
              << "  -h              Show this help message\n"
              << std::endl;
}

void print_statistics(FileMonitor& file_mon, ProcessMonitor& proc_mon) {
    auto file_stats = file_mon.get_statistics();
    auto proc_stats = proc_mon.get_statistics();
    
    std::cout << "\n========== System Monitor Statistics ==========\n";
    std::cout << "File Monitoring:\n";
    std::cout << "  Active Watches: " << file_stats["active_watches"] << "\n";
    
    std::cout << "\nProcess Monitoring:\n";
    std::cout << "  Total Processes: " << proc_stats["total_processes"] << "\n";
    std::cout << "  Running: " << proc_stats["running"] << "\n";
    std::cout << "  Sleeping: " << proc_stats["sleeping"] << "\n";
    std::cout << "  Zombie: " << proc_stats["zombie"] << "\n";
    std::cout << "===============================================\n" << std::endl;
}

int main(int argc, char* argv[]) {
    std::vector<std::string> watch_dirs;
    std::string log_file = "monitor.log";
    
    int opt;
    while ((opt = getopt(argc, argv, "d:l:h")) != -1) {
        switch (opt) {
            case 'd':
                watch_dirs.push_back(optarg);
                break;
            case 'l':
                log_file = optarg;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    if (watch_dirs.empty()) {
        watch_dirs.push_back("/tmp");
        watch_dirs.push_back("/var/log");
    }
    
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    
    std::cout << "Linux File & Process Monitor\n";
    std::cout << "============================\n";
    std::cout << "Log file: " << log_file << "\n";
    std::cout << "Monitoring directories:\n";
    for (const auto& dir : watch_dirs) {
        std::cout << "  - " << dir << "\n";
    }
    std::cout << "\nPress Ctrl+C to stop...\n" << std::endl;
    
    try {
        FileMonitor file_monitor(log_file);
        ProcessMonitor process_monitor(log_file);
        
        if (!file_monitor.initialize()) {
            std::cerr << "Failed to initialize file monitor" << std::endl;
            return 1;
        }
        
        if (!process_monitor.initialize()) {
            std::cerr << "Failed to initialize process monitor" << std::endl;
            return 1;
        }
        
        for (const auto& dir : watch_dirs) {
            if (!file_monitor.add_watch(dir)) {
                std::cerr << "Warning: Failed to add watch for " << dir << std::endl;
            }
        }
        
        file_monitor.start();
        process_monitor.start();
        
        auto last_stats = std::chrono::steady_clock::now();
        
        while (!shutdown_requested) {
            auto now = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                now - last_stats).count();
            
            if (elapsed >= 30) {
                print_statistics(file_monitor, process_monitor);
                last_stats = now;
            }
            
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        
        file_monitor.stop();
        process_monitor.stop();
        
        print_statistics(file_monitor, process_monitor);
        
        std::cout << "\nMonitoring stopped. Final statistics saved to " 
                  << log_file << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
