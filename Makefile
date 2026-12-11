CC = cc
CFLAGS = -std=c17 -Wall -Wextra -Wpedantic -g
CPPFLAGS = -D_POSIX_C_SOURCE=200809L

SOURCES := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
TARGET := build/minish
PARSER_TEST := build/parser_test

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

$(PARSER_TEST): test/parser_test.c src/parser.c src/parser.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -Isrc test/parser_test.c src/parser.c -o $(PARSER_TEST)

test: $(TARGET) $(PARSER_TEST)
	./$(PARSER_TEST)

clean:
	rm -rf build
