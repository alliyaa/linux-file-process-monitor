#!/bin/bash

# Example usage script for the Linux File & Process Monitor
# This demonstrates various monitoring scenarios

echo "Linux File & Process Monitor - Example Usage"
echo "=============================================="
echo ""

# Example 1: Monitor web server directories
monitor_web_server() {
    echo "Example 1: Web Server Monitoring"
    echo "Monitoring: /var/www, /etc/nginx, /etc/apache2"
    ./bin/monitor -d /var/www -d /etc/nginx -d /etc/apache2 -l webserver.log &
    MONITOR_PID=$!
    echo "Monitor started (PID: $MONITOR_PID)"
    echo "Log file: webserver.log"
    echo ""
}

# Example 2: Monitor user home directory
monitor_user_files() {
    echo "Example 2: User File Monitoring"
    echo "Monitoring: $HOME/Documents, $HOME/Downloads"
    ./bin/monitor -d "$HOME/Documents" -d "$HOME/Downloads" -l user_files.log &
    MONITOR_PID=$!
    echo "Monitor started (PID: $MONITOR_PID)"
    echo "Log file: user_files.log"
    echo ""
}

# Example 3: System security monitoring
monitor_security() {
    echo "Example 3: Security Monitoring"
    echo "Monitoring: /etc, /usr/bin, /tmp"
    ./bin/monitor -d /etc -d /usr/bin -d /tmp -l security.log &
    MONITOR_PID=$!
    echo "Monitor started (PID: $MONITOR_PID)"
    echo "Log file: security.log"
    echo ""
}

# Example 4: Development environment monitoring
monitor_development() {
    echo "Example 4: Development Environment"
    echo "Monitoring: /var/log, /tmp"
    ./bin/monitor -d /var/log -d /tmp -l development.log &
    MONITOR_PID=$!
    echo "Monitor started (PID: $MONITOR_PID)"
    echo "Log file: development.log"
    echo ""
}

# Main menu
echo "Select monitoring scenario:"
echo "1) Web Server Monitoring"
echo "2) User File Monitoring"
echo "3) Security Monitoring"
echo "4) Development Environment"
echo "5) Run all examples"
echo ""
read -p "Enter choice (1-5): " choice

case $choice in
    1)
        monitor_web_server
        ;;
    2)
        monitor_user_files
        ;;
    3)
        monitor_security
        ;;
    4)
        monitor_development
        ;;
    5)
        monitor_web_server
        sleep 2
        monitor_user_files
        sleep 2
        monitor_security
        sleep 2
        monitor_development
        ;;
    *)
        echo "Invalid choice"
        exit 1
        ;;
esac

echo "Monitoring active. Press Ctrl+C to stop all monitors."
echo ""
echo "To view logs in real-time:"
echo "  tail -f *.log"
echo ""
echo "To stop all monitors:"
echo "  pkill -SIGTERM monitor"
echo ""

# Wait for user interrupt
trap "echo 'Stopping all monitors...'; pkill -SIGTERM monitor; exit 0" SIGINT SIGTERM

# Keep script running
while true; do
    sleep 1
done
