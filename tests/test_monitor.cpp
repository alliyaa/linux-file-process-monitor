#include "file_monitor.h"
#include "process_monitor.h"
#include <iostream>
#include <cassert>
#include <unistd.h>
#include <sys/stat.h>
#include <fstream>

void test_file_monitor() {
    std::cout << "Testing FileMonitor..." << std::endl;
    
    FileMonitor monitor("test_file.log");
    
    assert(monitor.initialize() && "FileMonitor initialization failed");
    
    mkdir("/tmp/monitor_test", 0755);
    assert(monitor.add_watch("/tmp/monitor_test") && "Failed to add watch");
    
    monitor.start();
    
    std::ofstream test_file("/tmp/monitor_test/test.txt");
    test_file << "test data" << std::endl;
    test_file.close();
    
    sleep(1);
    
    unlink("/tmp/monitor_test/test.txt");
    rmdir("/tmp/monitor_test");
    
    sleep(1);
    
    monitor.stop();
    
    auto stats = monitor.get_statistics();
    assert(stats["active_watches"] >= 0 && "Invalid statistics");
    
    std::cout << "FileMonitor tests passed!" << std::endl;
    unlink("test_file.log");
}

void test_process_monitor() {
    std::cout << "Testing ProcessMonitor..." << std::endl;
    
    ProcessMonitor monitor("test_process.log");
    
    assert(monitor.initialize() && "ProcessMonitor initialization failed");
    
    monitor.start();
    
    sleep(2);
    
    auto stats = monitor.get_statistics();
    assert(stats["total_processes"] > 0 && "No processes detected");
    
    auto processes = monitor.get_process_list();
    assert(!processes.empty() && "Process list is empty");
    
    monitor.stop();
    
    std::cout << "ProcessMonitor tests passed!" << std::endl;
    unlink("test_process.log");
}

int main() {
    try {
        test_file_monitor();
        test_process_monitor();
        
        std::cout << "\nAll tests passed successfully!" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}
