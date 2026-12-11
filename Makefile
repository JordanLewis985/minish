CC = cc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -g
CPPFLAGS = -D_POSIX_C_SOURCE=200809L

SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
TARGET := build/minish

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

test: $(TARGET)

clean:
	rm -rf build