/*
 * chaos.c -- a "schedule shaker" for native runs (optional demo tool).
 *
 * LD_PRELOAD this library to inject random delays (sched_yield / usleep)
 * at exactly the points McMini treats as transitions: thread start,
 * mutex lock/unlock, semaphore wait/post, condition-variable operations.
 * It makes rare interleavings *more likely*, but it guarantees nothing --
 * compare how many native runs it takes to hit a bug with how quickly
 * McMini finds it (and proves the fixed version correct).
 *
 *   gcc -shared -fPIC -O2 -o chaos.so chaos.c -ldl -pthread
 *   CHAOS_US=300 LD_PRELOAD=./chaos.so ./1.2-split-personality
 *
 * Environment: CHAOS_US = maximum sleep in microseconds (default 200).
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

static int (*real_create)(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *);
static int (*real_lock)(pthread_mutex_t *);
static int (*real_unlock)(pthread_mutex_t *);
static int (*real_sem_wait)(sem_t *);
static int (*real_sem_post)(sem_t *);
static int (*real_cond_wait)(pthread_cond_t *, pthread_mutex_t *);
static int (*real_cond_signal)(pthread_cond_t *);
static int (*real_cond_broadcast)(pthread_cond_t *);
static unsigned max_us = 200;

static __thread uint64_t rng;

static void jitter(void) {
  if (rng == 0) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    rng = ((uint64_t)ts.tv_nsec << 20) ^ (uint64_t)getpid() ^
          (uint64_t)(uintptr_t)&rng ^ 0x9E3779B97F4A7C15ull;
  }
  rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
  switch (rng % 4) {
    case 0: break;
    case 1: sched_yield(); break;
    default: usleep((useconds_t)((rng >> 8) % (max_us + 1))); break;
  }
}

__attribute__((constructor)) static void chaos_init(void) {
  const char *e = getenv("CHAOS_US");
  if (e) max_us = (unsigned)atoi(e);
  real_create = dlsym(RTLD_NEXT, "pthread_create");
  real_lock = dlsym(RTLD_NEXT, "pthread_mutex_lock");
  real_unlock = dlsym(RTLD_NEXT, "pthread_mutex_unlock");
  real_sem_wait = dlsym(RTLD_NEXT, "sem_wait");
  real_sem_post = dlsym(RTLD_NEXT, "sem_post");
  /* condition variables are symbol-versioned in glibc */
  real_cond_wait = dlvsym(RTLD_NEXT, "pthread_cond_wait", "GLIBC_2.3.2");
  real_cond_signal = dlvsym(RTLD_NEXT, "pthread_cond_signal", "GLIBC_2.3.2");
  real_cond_broadcast = dlvsym(RTLD_NEXT, "pthread_cond_broadcast", "GLIBC_2.3.2");
  if (!real_cond_wait) real_cond_wait = dlsym(RTLD_NEXT, "pthread_cond_wait");
  if (!real_cond_signal) real_cond_signal = dlsym(RTLD_NEXT, "pthread_cond_signal");
  if (!real_cond_broadcast) real_cond_broadcast = dlsym(RTLD_NEXT, "pthread_cond_broadcast");
}

struct tramp { void *(*fn)(void *); void *arg; };
static void *trampoline(void *p) {
  struct tramp t = *(struct tramp *)p;
  free(p);
  jitter();
  return t.fn(t.arg);
}

int pthread_create(pthread_t *th, const pthread_attr_t *attr,
                   void *(*fn)(void *), void *arg) {
  struct tramp *t = malloc(sizeof *t);
  t->fn = fn; t->arg = arg;
  int r = real_create(th, attr, trampoline, t);
  jitter();
  return r;
}
int pthread_mutex_lock(pthread_mutex_t *m) { jitter(); return real_lock(m); }
int pthread_mutex_unlock(pthread_mutex_t *m) { int r = real_unlock(m); jitter(); return r; }
int sem_wait(sem_t *s) { jitter(); return real_sem_wait(s); }
int sem_post(sem_t *s) { int r = real_sem_post(s); jitter(); return r; }
int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m) { jitter(); return real_cond_wait(c, m); }
int pthread_cond_signal(pthread_cond_t *c) { jitter(); int r = real_cond_signal(c); jitter(); return r; }
int pthread_cond_broadcast(pthread_cond_t *c) { jitter(); int r = real_cond_broadcast(c); jitter(); return r; }
