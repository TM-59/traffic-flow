CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
LDLIBS  += -lm
PYTHON  ?= python3

MODEL   := src/lwr.c
HEADERS := src/lwr.h

.PHONY: all test check clean
all: test_lwr

test_lwr: $(MODEL) tests/test_lwr.c $(HEADERS) tests/check.h
	$(CC) $(CFLAGS) -o $@ $(MODEL) tests/test_lwr.c $(LDLIBS)

# Unit tests of the models against theory.
test: test_lwr
	./test_lwr

# Build and tests.
check: all test

clean:
	rm -f test_lwr theory_figs
