/*
 * ctf.h -- flag support for McMini Principles.
 *
 * A flag is a *receipt*: it is printed only when the program's invariant is
 * actually violated at run time.  Flags are salted per build:
 *
 *       make salt SALT=0x1234abcd      (writes common/salt.h)
 *
 * So a flag captured from one build is worthless for a build with a
 * different salt.  (Instructors: give each student or team their own salt.)
 * Using a header rather than a -D flag means the salt also reaches builds
 * made by McMini's Makefile_llvm, whose compiler flags we do not control.
 *
 * Design constraints (they matter for McMini):
 *   - No global variables and no synchronization in this file.  It must not
 *     add McMini transitions, and it must not add READ/WRITE events when a
 *     program is instrumented with McMini's LLVM data-race plugin.
 *   - ctf_fail() is a real, non-inlined function, so that in GDB you can do
 *         (gdb) break ctf_fail
 *     to stop at the exact moment an invariant breaks.
 */
#ifndef MCMINI_CTF_H
#define MCMINI_CTF_H

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(__has_include)
#  if __has_include("salt.h")
#    include "salt.h"
#  endif
#endif
#ifndef CTF_SALT
#  define CTF_SALT 0x5EEDC0DEu
#endif

static inline uint32_t ctf_mix(uint32_t h, uint32_t v) {
  for (int i = 0; i < 4; i++) {
    h ^= (v >> (8 * i)) & 0xffu;
    h *= 16777619u;                       /* FNV-1a prime */
  }
  return h;
}

static inline uint32_t ctf_hash_salted(uint32_t salt, unsigned chal,
                                       int a, int b) {
  uint32_t h = 2166136261u;               /* FNV-1a offset basis */
  h = ctf_mix(h, salt);
  h = ctf_mix(h, (uint32_t)chal);
  h = ctf_mix(h, (uint32_t)a);
  h = ctf_mix(h, (uint32_t)b);
  return h;
}

static inline uint32_t ctf_hash(unsigned chal, int a, int b) {
  return ctf_hash_salted((uint32_t)(CTF_SALT), chal, a, b);
}

/* chal is the lab number:  12 means "Lab 12". */
static void __attribute__((noinline, unused))
ctf_capture(unsigned chal, int a, int b) {
  printf("\n    >>> FLAG{LAB%u-%08x} <<<\n\n", chal,
         (unsigned)ctf_hash(chal, a, b));
  fflush(stdout);
}

static void __attribute__((noinline, unused))
ctf_fail(unsigned chal, int a, int b, const char *what,
         const char *file, int line) {
  ctf_capture(chal, a, b);
  fprintf(stderr, "%s:%d: invariant violated: %s\n", file, line, what);
  fflush(stderr);
}

/* Like assert(), but captures a flag first.  a and b are the "evidence". */
#define CTF_ASSERT(cond, chal, a, b)                                      \
  do {                                                                    \
    if (!(cond)) {                                                        \
      ctf_fail((chal), (a), (b), #cond, __FILE__, __LINE__);              \
      assert(cond);                                                       \
      abort();                   /* in case someone compiled -DNDEBUG */  \
    }                                                                     \
  } while (0)

#endif /* MCMINI_CTF_H */
