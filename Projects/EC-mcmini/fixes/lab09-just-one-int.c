/*
 * McMini Principles -- Part 5 (Condition variables), Lab 9: "Just One Int"
 *
 * The author of Lab 4 learned the lesson: always wait in a loop that checks
 * a predicate.  Main now waits for `done` to become 1.  The worker sets
 * `done` and signals.  The worker skips the mutex because, after all,
 * writing one int is atomic.
 *
 *   Build:  make lab09-just-one-int
 *   Hunt:   mcmini -f ./lab09-just-one-int
 */
#include <pthread.h>
#include <stdio.h>

pthread_mutex_t m;
pthread_cond_t done_cv;
int done = 0;                          /* the predicate */
int result = 0;

void *worker(void *arg) {
  (void)arg;
  result = 6 * 7;                      /* the long computation */
  pthread_mutex_lock(&m);
  done = 1;                            /* a single int store is atomic */
  pthread_cond_signal(&done_cv);
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t t;
  pthread_mutex_init(&m, NULL);
  pthread_cond_init(&done_cv, NULL);
  pthread_create(&t, NULL, worker, NULL);

  pthread_mutex_lock(&m);
  while (!done)                        /* textbook: wait in a loop */
    pthread_cond_wait(&done_cv, &m);
  pthread_mutex_unlock(&m);

  printf("result = %d\n", result);
  pthread_join(t, NULL);
  return 0;
}
