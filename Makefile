CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
LDLIBS  += -lm
PYTHON  ?= python3

.PHONY: all test check clean
all:

# Unit tests of the models against theory.
test:

# Build and tests.
check: all test

clean:
	rm -f test_lwr theory_figs
