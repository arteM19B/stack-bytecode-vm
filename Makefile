CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2
WARN = -std=c17 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS += -Iinclude -D_POSIX_C_SOURCE=200809L -D_DARWIN_C_SOURCE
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

.PHONY: test sanitize
SAN = -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer
CORE = $(filter-out src/main.c,$(SRC))

test: all
	mkdir -p build
	$(CC) $(CPPFLAGS) $(WARN) $(CFLAGS) tests/heap.c $(CORE) -o build/heap-test
	./build/heap-test
	$(PYTHON) tests/test_vm.py

sanitize:
	mkdir -p build
	$(CC) $(CPPFLAGS) $(WARN) $(SAN) $(SRC) -o vm-san
	$(CC) $(CPPFLAGS) $(WARN) $(SAN) tests/heap.c $(CORE) -o build/heap-san
	./build/heap-san
	VM=./vm-san $(PYTHON) tests/test_vm.py

.PHONY: bench
bench: vm $(patsubst %.asm,%.bc,$(wildcard benchmarks/*.asm))
	$(PYTHON) scripts/bench.py

.PHONY: plots
plots:
	$(PYTHON) scripts/plot.py

.PHONY: demo
demo: vm benchmarks/cycles.bc
	@$(PYTHON) scripts/demo.py

.PHONY: mark-sweep copying ref-counting
mark-sweep copying ref-counting: vm benchmarks/cycles.bc
	@$(PYTHON) scripts/demo.py $@
