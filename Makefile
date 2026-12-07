CC = gcc
CFLAGS ?= -O2 -g -Wall -Wextra
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -Ibackend/include
OS_FLAGS = -pthread -fopenmp
SOURCES := $(wildcard backend/src/*.c)
HEADERS := $(wildcard backend/include/*.h)

.PHONY: all test gui clean
all: build/bin/traffic_backend

build/bin/traffic_backend: $(SOURCES) $(HEADERS)
	mkdir -p build/bin
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c11 $(OS_FLAGS) $(SOURCES) -o $@

test: all
	python3 tests/test_backend.py ./build/bin/traffic_backend

gui:
	cmake -S . -B build-qt
	cmake --build build-qt

clean:
	rm -rf build build-qt
