# Shared build rules for every level directory.
# Each level's Makefile sets CTF_DIR (if needed) and includes this file.

CC         ?= gcc
CTF_DIR    ?= ../common
MCMINI_DIR ?= $(HOME)/mcmini
CFLAGS     := -g3 -O0 -Wall -Wextra -pthread $(EXTRA_CFLAGS)

SRCS := $(wildcard *.c)
BINS := $(SRCS:.c=)

.PHONY: all clean llvm-help
all: $(BINS)

# -g3 -O0: so that mcmini-gdb can show you every local variable.
$(BINS): %: %.c $(wildcard $(CTF_DIR)/*.h)
	$(CC) $(CFLAGS) -o $@ $< -pthread

# Instrumented build for McMini's data-race detection (Level 4 and 5).
# Usage:  make llvm-4.2      -> builds ./4.2-lazy-init_mcmini
# This simply delegates to McMini's own Makefile_llvm.
llvm-%:
	@src=$$(ls $*-*.c 2>/dev/null | head -n 1); \
	if [ -z "$$src" ]; then echo "No source file matching $*-*.c here."; exit 1; fi; \
	if [ ! -f "$(MCMINI_DIR)/Makefile_llvm" ]; then \
	  echo "Cannot find $(MCMINI_DIR)/Makefile_llvm -- set MCMINI_DIR=/path/to/mcmini"; exit 1; fi; \
	tgt="$(CURDIR)/$${src%.c}_mcmini"; \
	echo "+ make -C $(MCMINI_DIR) -f Makefile_llvm $$tgt"; \
	$(MAKE) --no-print-directory -C "$(MCMINI_DIR)" -f Makefile_llvm "$$tgt"

clean:
	rm -f $(BINS) *_mcmini *.o core core.*
