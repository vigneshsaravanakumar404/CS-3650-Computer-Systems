/*
 * McMini Principles -- Part 6 (Memory), Lab 13: "Benign, They Said"
 *
 * Classic lazy initialization with the "double-checked locking" trick:
 * check the flag without the lock (fast path), and only take the lock if
 * initialization seems necessary.  The assertion in client() never fires,
 * not natively and not under McMini.  Is the program correct?
 *
 *   Build:  make lab13-benign  &&  make llvm-lab13
 *   Hunt:   mcmini -f ./lab13-benign                 (plain: nothing found)
 *           mcmini -m 20 ./lab13-benign_mcmini       (instrumented)
 */
#include <pthread.h>
#include <stdio.h>
#include "../common/ctf.h"

pthread_mutex_t init_lock;
int initialized = 0;
int table_size = 0;                    /* set exactly once, by ensure_init */

static void ensure_init(void) {
  if (!initialized) {                  /* fast path: no lock once set up */
    pthread_mutex_lock(&init_lock);
    if (!initialized) {                /* double-check under the lock */
      table_size = 64;
      initialized = 1;
    }
    pthread_mutex_unlock(&init_lock);
  }
}

void *client(void *arg) {
  (void)arg;
  ensure_init();
  int sz = table_size;
  CTF_ASSERT(sz == 64, 13, sz, 0);
  return NULL;
}

int main(void) {
  pthread_t a, b;
  pthread_mutex_init(&init_lock, NULL);
  pthread_create(&a, NULL, client, NULL);
  pthread_create(&b, NULL, client, NULL);
  pthread_join(a, NULL);
  pthread_join(b, NULL);
  printf("table size: %d\n", table_size);
  return 0;
}
