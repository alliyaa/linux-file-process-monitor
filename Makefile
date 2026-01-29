CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2 -pthread
INCLUDES = -Iinclude
LDFLAGS = -pthread

TARGET = monitor
SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = bin

SOURCES = $(wildcard $(SRCDIR)/*.cpp)
OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(OBJDIR)/%.o)

.PHONY: all clean directories install

all: directories $(BINDIR)/$(TARGET)

directories:
	@mkdir -p $(OBJDIR) $(BINDIR)

$(BINDIR)/$(TARGET): $(OBJECTS)
	$(CXX) $(LDFLAGS) -o $@ $^
	@echo "Build complete: $@"

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c -o $@ $<

clean:
	rm -rf $(OBJDIR) $(BINDIR)
	rm -f *.log
	@echo "Clean complete"

install: all
	@echo "Installing to /usr/local/bin (requires sudo)"
	sudo cp $(BINDIR)/$(TARGET) /usr/local/bin/
	@echo "Installation complete"

uninstall:
	sudo rm -f /usr/local/bin/$(TARGET)
	@echo "Uninstallation complete"

test: all
	./$(BINDIR)/$(TARGET) -d /tmp -l test_monitor.log &
	@echo "Monitor started in background. Check test_monitor.log"
	@sleep 5
	@pkill -SIGTERM monitor
	@echo "Test complete"
