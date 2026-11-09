CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2
WARN = -std=c17 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L
SRC = $(wildcard src/*.c src/gc/*.c)
HEADERS = $(wildcard include/*.h)

.PHONY: all clean
all: vm

vm: $(SRC) $(HEADERS) Makefile
	$(CC) $(CPPFLAGS) $(WARN) $(CFLAGS) $(SRC) -o $@

clean:
	rm -f vm vm-san examples/*.bc benchmarks/*.bc

.PHONY: examples
all: examples
examples: $(patsubst %.asm,%.bc,$(wildcard examples/*.asm))

%.bc: %.asm scripts/asm.py include/bytecode.h
	$(PYTHON) scripts/asm.py $< -o $@
