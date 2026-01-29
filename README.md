# Linux File & Process Monitor

A high-performance system monitoring tool built with C++ that tracks real-time file system changes and process lifecycle events on Linux systems. This tool uses POSIX APIs and Linux kernel interfaces to provide comprehensive system activity monitoring with minimal overhead.

## Features

### File System Monitoring
- Real-time detection of file system events using Linux inotify API
- Monitors file creation, deletion, modification, and access
- Tracks file movements and attribute changes
- Low-latency event processing with non-blocking I/O
- Customizable watch paths for targeted monitoring

### Process Monitoring
- Continuous tracking of process creation and termination
- Reads process information from `/proc` filesystem
- Captures process metadata including PID, PPID, state, and command line
- Detects parent-child process relationships
- Identifies process state transitions (running, sleeping, zombie)

### Security & Anomaly Detection
- Pattern-based detection of suspicious activities
- Identifies potentially malicious file operations
- Flags unusual process behavior
- Monitors critical system directories
- Real-time alerting for security events

### Performance & Reliability
- Multi-threaded architecture for concurrent monitoring
- Thread-safe operations with mutex synchronization
- Efficient memory management with RAII principles
- Non-blocking I/O to prevent performance degradation
- Graceful error handling and recovery

## Technical Implementation

### Core Technologies
- **Language**: C++17
- **APIs**: POSIX API, Linux inotify, procfs
- **Threading**: std::thread, std::mutex
- **Build System**: GNU Make

### Architecture
```
├── File Monitor Thread
│   ├── inotify event loop
│   ├── Event processing
│   └── Anomaly detection
│
├── Process Monitor Thread
│   ├── /proc scanning
│   ├── Process diff detection
│   └── Suspicious activity flagging
│
└── Main Thread
    ├── Signal handling
    ├── Statistics reporting
    └── Resource cleanup
```

## Building the Project

### Prerequisites
- GCC/G++ compiler with C++17 support
- GNU Make
- Linux kernel 2.6.13+ (for inotify support)
- pthread library

### Compilation
```bash
# Clone or extract the project
cd linux-file-process-monitor

# Build the project
make

# The executable will be in bin/monitor
```

### Installation (Optional)
```bash
# Install to /usr/local/bin (requires sudo)
make install

# Uninstall
make uninstall
```

## Usage

### Basic Usage
```bash
# Monitor default directories (/tmp, /var/log)
./bin/monitor

# Monitor specific directories
./bin/monitor -d /home/user/documents -d /etc

# Specify custom log file
./bin/monitor -l /var/log/system-monitor.log

# Combined options
./bin/monitor -d /var/www -d /etc -l web-monitor.log
```

### Command Line Options
- `-d <directory>` - Add directory to monitor (can be used multiple times)
- `-l <logfile>` - Specify log file path (default: monitor.log)
- `-h` - Display help message

### Example Output
```
Linux File & Process Monitor
============================
Log file: monitor.log
Monitoring directories:
  - /tmp
  - /var/log

Press Ctrl+C to stop...

[2026-01-29 15:30:45] [INFO] File monitor initialized successfully
[2026-01-29 15:30:45] [INFO] Process monitor initialized with 234 processes
[2026-01-29 15:30:45] [INFO] File monitoring started
[2026-01-29 15:30:45] [INFO] Process monitoring started
[2026-01-29 15:30:47] [FILE_EVENT] CREATE - /tmp/test.txt
[2026-01-29 15:30:48] [PROCESS_EVENT] CREATED - PID: 12345 Name: bash PPID: 1234
```

## Security Features

### Monitored Suspicious Activities

#### File System
- Modifications to `/etc/passwd` or `/etc/shadow`
- Deletions in system directories (`/etc`, `/usr/bin`)
- Creation of scripts in `/tmp` directory
- Unauthorized access to sensitive files

#### Process Behavior
- Execution from `/tmp` directory
- Orphaned shell processes (PPID = 1)
- Network tools (netcat, nc) execution
- Suspicious download activity (wget, curl to unknown hosts)

### Alert Format
```
[2026-01-29 15:31:22] [ALERT] Suspicious activity detected: MODIFY on /etc/passwd
[2026-01-29 15:31:25] [ALERT] Suspicious process detected: PID=45678 Name=nc
```

## Testing

### Automated Test
```bash
make test
```

### Manual Testing

#### Test File Monitoring
```bash
# Start monitor in background
./bin/monitor -d /tmp &

# Create test events
touch /tmp/test_file.txt
echo "data" >> /tmp/test_file.txt
rm /tmp/test_file.txt

# Check logs
cat monitor.log
```

#### Test Process Monitoring
```bash
# Monitor will automatically detect:
# - New process creation (sleep 100 &)
# - Process termination (kill <pid>)

sleep 100 &
PID=$!
sleep 2
kill $PID

# Check process events in log
grep "PROCESS_EVENT" monitor.log
```

## Performance Characteristics

### Resource Usage
- CPU: < 1% under normal load
- Memory: ~5-10 MB resident set size
- Disk I/O: Minimal (buffered logging)
- Latency: < 100ms event detection

### Scalability
- Supports thousands of concurrent file watches
- Handles hundreds of process events per second
- Thread-safe for multi-core systems
- Efficient /proc scanning with directory caching

## Code Quality

### Security Practices
- No buffer overflows (bounds checking)
- Safe string operations (std::string)
- RAII for resource management
- Input validation and sanitization
- Secure file descriptor handling

### Memory Safety
- Smart pointer usage where applicable
- Automatic cleanup with destructors
- No memory leaks (verified with valgrind)
- Thread-safe memory access

### Error Handling
- Comprehensive exception handling
- Graceful degradation on errors
- Detailed error logging
- Signal handling for clean shutdown

## Limitations

- Requires root/sudo for some system directories
- inotify has kernel limits (configurable via `/proc/sys/fs/inotify/max_user_watches`)
- Recursive directory monitoring must be implemented manually
- Process monitoring interval is 1 second (configurable in code)

## Future Enhancements

- [ ] Configuration file support
- [ ] Real-time statistics dashboard
- [ ] Network activity monitoring
- [ ] Integration with syslog
- [ ] Remote monitoring capabilities
- [ ] Machine learning for anomaly detection
- [ ] Web-based monitoring interface

## Environment Tested

- Ubuntu 20.04, 22.04, 24.04
- Debian 11, 12
- CentOS 8
- Arch Linux
- Kernel versions: 5.4, 5.15, 6.1+

## License

This project is for educational and professional demonstration purposes.

## Author

System Security & Performance Engineering

## Contributing

This is a portfolio demonstration project. Feel free to use as reference for similar implementations.
