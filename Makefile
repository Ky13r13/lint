CC ?= cc
CFLAGS ?= -O2 -std=c17 -Wall -Wextra -Wpedantic
RATIONAL = research/rational.c research/rational_dimension.c
COMPILER = src/lintc.c src/check.c src/parse.c $(RATIONAL)
SCALAR_TESTS = $(patsubst src/%.c,build/%,$(wildcard src/test_*.c)) build/main
RESEARCH_TESTS = $(patsubst research/%.c,build/%,$(wildcard research/test_*.c))

.PHONY: all test
all: build/lintc

build:
	mkdir -p $@

build/lintc: $(COMPILER) src/kernels.h src/lintc.h src/quantity.h src/precision.h research/rational*.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(COMPILER) $(LDFLAGS) -lm -o $@

$(SCALAR_TESTS): build/%: src/%.c src/quantity.c src/quantity.h src/precision.h $(RATIONAL) research/rational*.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) -lm -o $@

$(RESEARCH_TESTS): build/%: research/%.c $(RATIONAL) research/shared_dimension.c $(wildcard research/*.h) src/quantity.h src/precision.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -UNDEBUG $(filter %.c,$^) $(LDFLAGS) -lm -o $@

test: build/accuracy build/lintc $(SCALAR_TESTS) $(RESEARCH_TESTS)
	@set -e; for test in build/accuracy $(SCALAR_TESTS) $(RESEARCH_TESTS); do ./$$test; done
	CC="$(CC)" sh tests/smoke.sh

build/accuracy: tests/accuracy.c src/kernels.h src/precision.h | build
	$(CC) $(CPPFLAGS) $(CFLAGS) -UNDEBUG $< $(LDFLAGS) -lm -o $@
