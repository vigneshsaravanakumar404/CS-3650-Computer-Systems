/*
 * McMini Principles -- Part 5 (Condition variables), Lab 10: "Wake Me Up Before You Go"
 *
 * Two producers each add one item; two consumers each remove one.  A
 * consumer that finds no items waits on a condition variable until a
 * producer signals.  Every access to `items` is under the mutex.
 *
 *   Build:  make lab10-wake-me-up
 *   Hunt:   mcmini -f ./lab10-wake-me-up
 */
#include <pthread.h>
#include <stdio.h>
#if __has_include("../common/ctf.h")
#include "../common/ctf.h"
#else
#include <assert.h>
#define CTF_ASSERT(cond, chal, a, b) assert(cond)
#endif

pthread_mutex_t m;
pthread_cond_t nonempty;
int items = 0;                         /* protected by m */

void *producer(void *arg) {
  (void)arg;
  pthread_mutex_lock(&m);
  items++;
  pthread_cond_signal(&nonempty);
  pthread_mutex_unlock(&m);
  return NULL;
}

void *consumer(void *arg) {
  (void)arg;
  pthread_mutex_lock(&m);
  while (items == 0)
    pthread_cond_wait(&nonempty, &m);  /* a producer will wake us */
  items--;
  int left = items;
  pthread_mutex_unlock(&m);
  CTF_ASSERT(left >= 0, 10, left, 0);
  return NULL;
}

int main(void) {
  pthread_t c1, c2, p1, p2;
  pthread_mutex_init(&m, NULL);
  pthread_cond_init(&nonempty, NULL);

  pthread_create(&c1, NULL, consumer, NULL);   /* McMini thread 1 */
  pthread_create(&c2, NULL, consumer, NULL);   /* McMini thread 2 */
  pthread_create(&p1, NULL, producer, NULL);   /* McMini thread 3 */
  pthread_create(&p2, NULL, producer, NULL);   /* McMini thread 4 */
  pthread_join(c1, NULL);
  pthread_join(c2, NULL);
  pthread_join(p1, NULL);
  pthread_join(p2, NULL);
  printf("items left: %d\n", items);
  return 0;
}
