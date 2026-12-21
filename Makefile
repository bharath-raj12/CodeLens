CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS = -Iinclude
COMMON = src/analyzer.c src/keywords.c src/report.c
HEADERS = include/analyzer.h include/keywords.h include/report.h

.PHONY: all test run clean
all: build/codelens

build:
	mkdir -p build

build/codelens: src/main.c $(COMMON) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c $(COMMON) -o $@

build/test_analyzer: tests/test_analyzer.c $(COMMON) $(HEADERS) | build
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_analyzer.c $(COMMON) -o $@

test: build/codelens build/test_analyzer
	./build/test_analyzer

run: build/codelens
	./build/codelens

clean:
	rm -f build/codelens build/test_analyzer
