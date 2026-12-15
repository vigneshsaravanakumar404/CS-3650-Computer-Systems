/*
 * McMini Principles -- Part 2 (Ordering), Lab 4: "Did You Hear That?"
 *
 * Main starts a loader thread and waits on a condition variable until the
 * loader signals that the assets are ready.  The signal is sent while
 * holding the mutex, exactly as the textbook says.
 *
 *   Build:  make lab04-did-you-hear-that
 *   Hunt:   mcmini -f ./lab04-did-you-hear-that
 */
#include <pthread.h>
#include <stdio.h>

pthread_mutex_t m;
pthread_cond_t ready_cv;
int assets = 0;
int ready = 0;

void *loader(void *arg) {
  (void)arg;
  assets = 7;                          /* "load" the assets */
  pthread_mutex_lock(&m);
  ready = 1;
  pthread_cond_signal(&ready_cv);      /* tell main we are ready */
  pthread_mutex_unlock(&m);
  return NULL;
}

int main(void) {
  pthread_t t;
  pthread_mutex_init(&m, NULL);
  pthread_cond_init(&ready_cv, NULL);

  pthread_create(&t, NULL, loader, NULL);
  printf("main: waiting for assets...\n");

  pthread_mutex_lock(&m);
  while (!ready)
    pthread_cond_wait(&ready_cv, &m);    /* sleep until the loader is done */
  pthread_mutex_unlock(&m);

  printf("main: %d assets loaded\n", assets);
  pthread_join(t, NULL);
  return 0;
}
