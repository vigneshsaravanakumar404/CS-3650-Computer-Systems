/*
 * McMini Principles -- Part 2 (Ordering), Lab 3: "A Mutex Is Not a Clock"
 *
 * To save start-up time, the service launches its job scheduler thread
 * *before* it finishes loading the configuration.  That's fine, says the
 * author: the config pointer is protected by a mutex, and the scheduler
 * takes that mutex before it reads the config.
 *
 *   Build:  make lab03-not-a-clock
 *   Run:    for i in $(seq 1000); do ./lab03-not-a-clock > /dev/null || echo CRASH; done
 *   Hunt:   mcmini -f ./lab03-not-a-clock
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>

struct config {
  int max_jobs;
  const char *name;
};

pthread_mutex_t cfg_lock;
sem_t cfg_ready;
struct config *cfg = NULL;       /* protected by cfg_lock */

static struct config *load_config(void) {
  struct config *c = malloc(sizeof *c);
  c->max_jobs = 4;
  c->name = "production";
  return c;
}

void *scheduler(void *arg) {
  (void)arg;
  sem_wait(&cfg_ready);
  pthread_mutex_lock(&cfg_lock);
  int jobs = cfg->max_jobs;      /* we hold the lock, and so this is safe */
  pthread_mutex_unlock(&cfg_lock);
  printf("scheduler: running up to %d jobs\n", jobs);
  return NULL;
}

int main(void) {
  pthread_t t;
  pthread_mutex_init(&cfg_lock, NULL);
  sem_init(&cfg_ready, 0, 0);

  pthread_create(&t, NULL, scheduler, NULL);   /* start early: saves time */

  pthread_mutex_lock(&cfg_lock);
  cfg = load_config();
  pthread_mutex_unlock(&cfg_lock);
  sem_post(&cfg_ready);
  printf("main: configuration '%s' loaded\n", cfg->name);

  pthread_join(t, NULL);
  free(cfg);
  return 0;
}
