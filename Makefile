CC      ?= cc
CFLAGS  ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror
LDLIBS  += -lm
PYTHON  ?= python3

MODEL   := $(filter-out src/svg.c,$(wildcard src/*.c))
HEADERS := $(wildcard src/*.h)
FIGS    := tests/theory_figs.c $(wildcard tests/figs_*.c)
TESTS   := $(patsubst tests/%.c,%,$(wildcard tests/test_*.c))

.PHONY: all test check clean theory-figs theory-check
all: $(TESTS) theory_figs

$(TESTS): %: $(MODEL) tests/%.c $(HEADERS) tests/check.h tests/helpers.h
	$(CC) $(CFLAGS) -o $@ $(MODEL) tests/$@.c $(LDLIBS)

# Unit tests of the models against theory.
test: $(TESTS)
	@set -e; for t in $(TESTS); do echo "== $$t"; ./$$t; done

# Regenerates the figures of docs/theory and docs/theory/figures/values.md.
theory_figs: $(MODEL) src/svg.c $(FIGS) $(HEADERS) tests/figs.h tests/helpers.h
	$(CC) $(CFLAGS) -o $@ $(MODEL) src/svg.c $(FIGS) $(LDLIBS)

theory-figs: theory_figs
	mkdir -p docs/theory/figures
	./theory_figs docs/theory/figures

# Fails when a statement has no figure, a figure or link is broken, a function or test named in
# docs/theory is gone, or a public function is undocumented.
theory-check:
	$(PYTHON) scripts/theory_check.py

# Build, tests and the theory handbook check.
check: all test theory-check

clean:
	rm -f $(TESTS) theory_figs
