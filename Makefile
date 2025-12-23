# dupfind Makefile
# POSIX-compliant build system for duplicate file finder
#
# Usage:
#   make          Build release binary
#   make debug    Build with debug symbols and sanitizers
#   make clean    Remove build artifacts
#   make install  Install to $(DESTDIR)$(PREFIX)/bin

# Configuration
CC ?= gcc
PREFIX ?= /usr/local
DESTDIR ?=

# Compiler flags
CFLAGS_BASE = -std=c99 -Wall -Wextra -Werror -I$(INCDIR)
CFLAGS_RELEASE = $(CFLAGS_BASE) -O2

# Debug flags: sanitizers not available on Windows/MinGW
ifeq ($(OS),Windows_NT)
    CFLAGS_DEBUG = $(CFLAGS_BASE) -g -O0
else
    CFLAGS_DEBUG = $(CFLAGS_BASE) -g -O0 -fsanitize=address -fsanitize=undefined
endif

# Default CFLAGS (used when not explicitly overridden by target)
CFLAGS = $(CFLAGS_RELEASE)

# Directories
SRCDIR = src
INCDIR = include
OBJDIR = obj
BINDIR = .

# Source files
SRCS = $(SRCDIR)/main.c \
       $(SRCDIR)/error.c \
       $(SRCDIR)/io.c \
       $(SRCDIR)/scan.c \
       $(SRCDIR)/hash.c \
       $(SRCDIR)/store.c

# Object files (release)
OBJS = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%.o)

# Object files (debug)
OBJS_DEBUG = $(SRCS:$(SRCDIR)/%.c=$(OBJDIR)/%-debug.o)

# Detect Windows
ifeq ($(OS),Windows_NT)
    TARGET = $(BINDIR)/dupfind.exe
    TARGET_DEBUG = $(BINDIR)/dupfind-debug.exe
    RM = del /Q
    RMDIR = rmdir /S /Q
    MKDIR = mkdir
else
    TARGET = $(BINDIR)/dupfind
    TARGET_DEBUG = $(BINDIR)/dupfind-debug
    RM = rm -f
    RMDIR = rm -rf
    MKDIR = mkdir -p
endif

# Default target
.PHONY: all
all: release

# Release build
.PHONY: release
release: CFLAGS = $(CFLAGS_RELEASE)
release: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJDIR)/%.o: $(SRCDIR)/%.c $(INCDIR)/dupfind.h | $(OBJDIR)
	$(CC) $(CFLAGS) -c -o $@ $<

# Debug build
.PHONY: debug
debug: CFLAGS = $(CFLAGS_DEBUG)
debug: $(TARGET_DEBUG)

$(TARGET_DEBUG): $(OBJS_DEBUG)
	$(CC) $(CFLAGS_DEBUG) -o $@ $^

$(OBJDIR)/%-debug.o: $(SRCDIR)/%.c $(INCDIR)/dupfind.h | $(OBJDIR)
	$(CC) $(CFLAGS_DEBUG) -c -o $@ $<

# Create object directory
$(OBJDIR):
	$(MKDIR) $(OBJDIR)

# Clean
.PHONY: clean
clean:
ifeq ($(OS),Windows_NT)
	-$(RMDIR) $(OBJDIR) 2>NUL
	-$(RM) $(TARGET) 2>NUL
	-$(RM) $(TARGET_DEBUG) 2>NUL
else
	$(RMDIR) $(OBJDIR)
	$(RM) $(TARGET) $(TARGET_DEBUG)
endif

# Install
.PHONY: install
install: $(TARGET)
ifeq ($(OS),Windows_NT)
	@echo Install not supported on Windows. Copy $(TARGET) manually.
else
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/dupfind
endif

# Uninstall
.PHONY: uninstall
uninstall:
ifeq ($(OS),Windows_NT)
	@echo Uninstall not supported on Windows.
else
	$(RM) $(DESTDIR)$(PREFIX)/bin/dupfind
endif

# Run tests (placeholder)
.PHONY: test
test: $(TARGET)
	@echo "Running tests..."
	./$(TARGET) --help
	./$(TARGET) --version

# Print variables for debugging
.PHONY: vars
vars:
	@echo "CC = $(CC)"
	@echo "CFLAGS = $(CFLAGS)"
	@echo "SRCS = $(SRCS)"
	@echo "OBJS = $(OBJS)"
	@echo "TARGET = $(TARGET)"
