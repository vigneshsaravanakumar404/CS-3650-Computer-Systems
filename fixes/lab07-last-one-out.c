/*
 * McMini Principles -- Part 4 (Deadlock), Lab 7: "Last One Out"
 *
 * A worker processes up to two jobs, checking before each one whether the
 * service is shutting down.  To shut down cleanly, main sets the state to
 * STOPPING and then waits for the worker to finish, so that the final job
 * count it prints is exact.
 *
 * Deadlocks are not only about two mutexes.
 *
 *   Build:  make lab07-last-one-out
 *   Hunt:   mcmini -f ./lab07-last-one-out
 */
#include <pthread.h>
#include <stdio.h>

enum state { RUNNING, STOPPING };

pthread_mutex_t state_lock;
enum state state = RUNNING;          /* protected by state_lock */
int jobs_done = 0;                   /* protected by state_lock */

void *worker(void *arg) {
  (void)arg;
  for (int i = 0; i < 2; i++) {
    pthread_mutex_lock(&state_lock);
    if (state == STOPPING) {
      pthread_mutex_unlock(&state_lock);
      break;
    }
    jobs_done++;                     /* "process" one job */
    pthread_mutex_unlock(&state_lock);
  }
  return NULL;
}

static void shutdown_service(pthread_t w) {
  pthread_mutex_lock(&state_lock);
  state = STOPPING;
  pthread_mutex_unlock(&state_lock);
  pthread_join(w, NULL);             /* wait for the worker to notice */
  pthread_mutex_lock(&state_lock);
  printf("shutdown complete after %d job(s)\n", jobs_done);
  pthread_mutex_unlock(&state_lock);
}

int main(void) {
  pthread_t w;
  pthread_mutex_init(&state_lock, NULL);
  pthread_create(&w, NULL, worker, NULL);
  printf("service started\n");
  shutdown_service(w);
  return 0;
}
