/*
 * McMini Principles -- Part 6 (Memory), Lab 12 (ADVANCED): "Torn Snapshot"
 * Tools: Makefile_llvm (LLVM plugin), mcmini, mcmini-gdb
 *
 * A drone flies along the line x + y == 100.  The pilot thread moves it
 * one step at a time, updating both coordinates under pos_lock.  A
 * telemetry thread takes a quick peek at the position without the lock --
 * it only reads, after all.
 *
 *   1. Run plain McMini.  It finds nothing.  Explain why.
 *   2. Instrument with the LLVM plugin.  McMini now reports a data race.
 *   3. Let McMini continue past the race.  Telemetry now sees positions
 *      that are not on the line.  There are two different torn snapshots;
 *      each is a flag.
 *   4. The instrumented trace is long and noisy (every READ and WRITE is
 *      now a transition).  Use mcmini-gdb to stop inside the telemetry
 *      thread and print its locals and the globals at the critical moment.
 *
 *   Build:  make lab12-torn-snapshot  &&  make llvm-lab12
 *   Hunt:   mcmini -f ./lab12-torn-snapshot
 *           mcmini -m 12 ./lab12-torn-snapshot_mcmini
 *           mcmini -m 12 --continue-after-data-race ./lab12-torn-snapshot_mcmini
 *   Args:   [nsteps]  (default 1)
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/ctf.h"

pthread_mutex_t pos_lock;
int pos_x = 50;                        /* invariant: pos_x + pos_y == 100 */
int pos_y = 50;
int nsteps = 1;

void *pilot(void *arg) {
  (void)arg;
  for (int step = 0; step < nsteps; step++) {
    pthread_mutex_lock(&pos_lock);
    pos_x += 10;
    pos_y -= 10;
    pthread_mutex_unlock(&pos_lock);
  }
  return NULL;
}

void *telemetry(void *arg) {
  (void)arg;
  int x = pos_x;                       /* just a quick peek: no lock needed */
  int y = pos_y;
  CTF_ASSERT(x + y == 100, 12, x + y, 0);
  printf("telemetry: (%d, %d)\n", x, y);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc > 1)
    nsteps = atoi(argv[1]);
  pthread_t p, t;
  pthread_mutex_init(&pos_lock, NULL);
  pthread_create(&p, NULL, pilot, NULL);       /* McMini thread 1 */
  pthread_create(&t, NULL, telemetry, NULL);   /* McMini thread 2 */
  pthread_join(p, NULL);
  pthread_join(t, NULL);
  printf("final position: (%d, %d)\n", pos_x, pos_y);
  return 0;
}
