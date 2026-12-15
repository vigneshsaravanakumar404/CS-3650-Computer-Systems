/*
 * McMini Principles -- Part 7 (Capstone), Lab 15 (ADVANCED): "Writer's Block"
 * Tools: mcmini, mcmini-gdb
 *
 * A real bug, found in DMTCP (Distributed MultiThreaded CheckPointing)
 * and fixed only in commit a79db09 as part of PR #1305, in October 2026.
 * It is reduced here to three threads and two locks.
 *
 * DMTCP saves a running program to disk (a checkpoint) so that it can be
 * restarted later.  It must not stop a thread in the middle of certain
 * library calls, such as pthread_create(), malloc() and free(): a thread
 * that is half created, or an allocator that is half updated, cannot be
 * saved safely.  DMTCP therefore wraps those calls, and its checkpoint
 * thread waits until no thread is inside a wrapper.
 *
 * The three threads:
 *   creator           an application thread inside DMTCP's
 *                     pthread_create() wrapper, starting a new thread.
 *   exiter            an application thread that is exiting.  On its way
 *                     out, the C library frees an old cached thread stack,
 *                     through DMTCP's free() wrapper.
 *   checkpointer      DMTCP's checkpoint thread acquires the wrapper_lock
 *                     before checkpointing in order to safely pause any
 *                     application threads while it is checkpointing.
 *
 * The two locks:
 *   wrapper_lock      DMTCP's wrapper lock: a reader-writer lock.  The
 *                     wrappers for pthread_create(), free(), ... take it
 *                     for reading.  The checkpoint thread takes it for
 *                     writing, to hold the program still while it saves
 *                     it.  Waiting writers go first, so that a checkpoint
 *                     can never be starved by a stream of readers.
 *   stack_cache_lock  a lock inside the C library that protects its
 *                     cache of thread stacks.
 *
 * The reader-writer lock is correct, and every lock is released on every
 * path.  Yet once in a while a checkpoint hangs forever.
 *
 * After you fix it (keeping the lock writer-preferred), answer these two
 * questions in your write-up:
 *   1. Why could DMTCP not simply make the creator take stack_cache_lock
 *      before wrapper_lock?  (Look at where each lock really lives.)
 *   2. Initializing wrapper_lock without the writer-preferred attribute
 *      (passing NULL to rwlock_init()) would also break the cycle; try it
 *      with McMini.  What would that cost DMTCP?
 *
 *   Build:  make lab15-writers-block
 *   Hunt:   mcmini -f ./lab15-writers-block
 *   Dig:    mcmini-gdb -f ./lab15-writers-block
 */
#define _GNU_SOURCE                    /* for the *_np rwlock attributes */
#include <pthread.h>
#include <stdio.h>

/* ---------- a reader-writer lock ----------
 *
 * An implementation of pthread_rwlock_init(), pthread_rwlock_rdlock(),
 * pthread_rwlock_wrlock() and pthread_rwlock_unlock(), named rwlock_*.
 * Like pthread_rwlock_init(), rwlock_init() takes an optional attribute.
 * With the kind PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP (see
 * pthread_rwlockattr_setkind_np(3)), the lock is writer-preferred: once
 * a writer is waiting, new readers wait too.
 *
 * An rwlock is sometimes called an exclusive-shared lock: a writer
 * acquires an exclusive lock, and a reader acquires a shared lock.
 */
typedef struct {
  pthread_mutex_t m;
  pthread_cond_t readers_ok;
  pthread_cond_t writer_ok;
  int readers;                         /* readers holding the lock */
  int writer;                          /* 1 if a writer holds the lock */
  int waiting_writers;                 /* writers waiting for the lock */
  int prefer_writer;                   /* 1 if writer-preferred */
} rwlock_t;

static void rwlock_init(rwlock_t *l, const pthread_rwlockattr_t *attr) {
  int kind = PTHREAD_RWLOCK_PREFER_READER_NP;
  if (attr != NULL)
    pthread_rwlockattr_getkind_np(attr, &kind);
  pthread_mutex_init(&l->m, NULL);
  pthread_cond_init(&l->readers_ok, NULL);
  pthread_cond_init(&l->writer_ok, NULL);
  l->readers = l->writer = l->waiting_writers = 0;
  l->prefer_writer = (kind == PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP);
}

static void rwlock_rdlock(rwlock_t *l) {
  pthread_mutex_lock(&l->m);
  while (l->writer || (l->prefer_writer && l->waiting_writers > 0))
    pthread_cond_wait(&l->readers_ok, &l->m);
  l->readers++;
  pthread_mutex_unlock(&l->m);
}

static void rwlock_wrlock(rwlock_t *l) {
  pthread_mutex_lock(&l->m);
  l->waiting_writers++;
  while (l->writer || l->readers > 0)
    pthread_cond_wait(&l->writer_ok, &l->m);
  l->waiting_writers--;
  l->writer = 1;
  pthread_mutex_unlock(&l->m);
}

/* Releases a write lock or a read lock, whichever the caller holds.  No
 * reader can hold the lock while a writer does, and so writer == 1 means
 * the caller is the writer. */
static void rwlock_unlock(rwlock_t *l) {
  pthread_mutex_lock(&l->m);
  if (l->writer) {                     /* release the write lock */
    l->writer = 0;
    if (l->waiting_writers > 0)
      pthread_cond_signal(&l->writer_ok);
    if (!l->prefer_writer || l->waiting_writers == 0)
      pthread_cond_broadcast(&l->readers_ok);
  } else {                             /* release a read lock */
    l->readers--;
    if (l->readers == 0)
      pthread_cond_signal(&l->writer_ok);
  }
  pthread_mutex_unlock(&l->m);
}

/* ---------- the program ---------- */
rwlock_t wrapper_lock;                 /* DMTCP's wrapper lock */
pthread_mutex_t stack_cache_lock;      /* the C library's stack-cache lock */

/* DMTCP's wrapper around free(). */
static void free_wrapper(void) {
  rwlock_rdlock(&wrapper_lock);
  /* ... call the real free() ... */
  rwlock_unlock(&wrapper_lock);
}

/* A thread inside DMTCP's pthread_create() wrapper. */
void *creator(void *arg) {
  (void)arg;
  rwlock_rdlock(&wrapper_lock);
  pthread_mutex_lock(&stack_cache_lock);   /* inside the real pthread_create() */
  /* ... reuse a stack from the cache ... */
  pthread_mutex_unlock(&stack_cache_lock);
  rwlock_unlock(&wrapper_lock);
  return NULL;
}

/* A detached thread that is exiting.  The stack cache is full: the C
 * library evicts the oldest stack (freeing it) and caches this one. */
void *exiter(void *arg) {
  (void)arg;
  pthread_mutex_lock(&stack_cache_lock);
  free_wrapper();                          /* free the evicted stack */
  /* ... put this thread's stack into the cache ... */
  pthread_mutex_unlock(&stack_cache_lock);
  return NULL;
}

/* DMTCP's checkpoint thread. */
void *checkpointer(void *arg) {
  (void)arg;
  rwlock_wrlock(&wrapper_lock);            /* hold the program still */
  printf("checkpoint taken\n");
  rwlock_unlock(&wrapper_lock);
  return NULL;
}

int main(void) {
  pthread_t c, e, k;
  pthread_rwlockattr_t attr;

  pthread_rwlockattr_init(&attr);         /* writer-preferred, like DMTCP's */
  pthread_rwlockattr_setkind_np(&attr, PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP);
  rwlock_init(&wrapper_lock, &attr);
  pthread_rwlockattr_destroy(&attr);
  pthread_mutex_init(&stack_cache_lock, NULL);

  pthread_create(&c, NULL, creator, NULL);        /* McMini thread 1 */
  pthread_create(&e, NULL, exiter, NULL);         /* McMini thread 2 */
  pthread_create(&k, NULL, checkpointer, NULL);   /* McMini thread 3 */
  pthread_join(c, NULL);
  pthread_join(e, NULL);
  pthread_join(k, NULL);
  printf("done\n");
  return 0;
}
