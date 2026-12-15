/*
 * McMini Principles -- Part 7 (Capstone), Lab 14: "The Pipeline"
 *
 * A miniature job pipeline: main enqueues jobs into a queue, two workers
 * take jobs and process them, and main shuts the queue down when it has
 * nothing more to send.  It has passed code review twice.
 *
 * This program contains THREE independent concurrency bugs, of three
 * different kinds.  McMini will show you one at a time: fix the bug it
 * finds, re-run, and it will find the next.  One of the three is
 * invisible until you rebuild with the LLVM data-race plugin.
 *
 *   Build:  make lab14-pipeline       (and later:  make llvm-lab14)
 *   Hunt:   mcmini -f ./lab14-pipeline
 *   Dig:    mcmini-gdb -f ./lab14-pipeline
 *   Args:   ./lab14-pipeline [njobs]   (default 2)
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/ctf.h"

#define QCAP 8
#define NWORKERS 2

struct queue {
  pthread_mutex_t m;
  pthread_cond_t nonempty;
  int items[QCAP];
  int count;                           /* protected by m */
  int closed;                          /* protected by m */
};

struct queue q;
int processed = 0;                     /* total jobs processed */
int njobs = 2;

static void q_init(struct queue *qq) {
  pthread_mutex_init(&qq->m, NULL);
  pthread_cond_init(&qq->nonempty, NULL);
  qq->count = 0;
  qq->closed = 0;
}

static void q_put(struct queue *qq, int job) {
  pthread_mutex_lock(&qq->m);
  qq->items[qq->count++] = job;
  pthread_cond_signal(&qq->nonempty);
  pthread_mutex_unlock(&qq->m);
}

static void q_close(struct queue *qq) {
  pthread_mutex_lock(&qq->m);
  qq->closed = 1;
  pthread_cond_signal(&qq->nonempty);  /* wake the workers so that they can exit */
  pthread_mutex_unlock(&qq->m);
}

/* Returns 1 and a job in *job, or 0 if the queue is closed and empty. */
static int q_take(struct queue *qq, int *job) {
  pthread_mutex_lock(&qq->m);
  if (qq->count == 0 && !qq->closed)
    pthread_cond_wait(&qq->nonempty, &qq->m);
  if (qq->count == 0 && qq->closed) {
    pthread_mutex_unlock(&qq->m);
    return 0;
  }
  qq->count--;
  CTF_ASSERT(qq->count >= 0, 14, qq->count, 0);
  *job = qq->items[qq->count];
  pthread_mutex_unlock(&qq->m);
  return 1;
}

static int process(int job) { return job * job; }

void *worker(void *arg) {
  (void)arg;
  int job, done_here = 0;
  while (q_take(&q, &job)) {
    (void)process(job);
    processed++;                       /* bookkeeping */
    done_here++;
  }
  printf("worker exiting after %d job(s)\n", done_here);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc > 1)
    njobs = atoi(argv[1]);
  if (njobs > QCAP) njobs = QCAP;

  q_init(&q);
  pthread_t w[NWORKERS];
  for (int i = 0; i < NWORKERS; i++)
    pthread_create(&w[i], NULL, worker, NULL);  /* McMini threads 1, 2 */

  for (int j = 1; j <= njobs; j++)
    q_put(&q, j);
  q_close(&q);

  for (int i = 0; i < NWORKERS; i++)
    pthread_join(w[i], NULL);

  printf("processed %d of %d jobs\n", processed, njobs);
  CTF_ASSERT(processed == njobs, 14, processed, njobs);
  return 0;
}
