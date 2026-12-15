/*
 * McMini Principles -- Part 6 (Memory), Lab 11: "The Decoy"
 *
 * Two threads each add n to a shared counter, and the program checks the
 * total.  Plain McMini finds nothing wrong.  A native run with a large n
 * disagrees.  Then you will recompile it with McMini's LLVM plugin, which
 * turns every read and write of a global variable into something McMini
 * can see.
 *
 *   Build:  make lab11-decoy  &&  make llvm-lab11
 *   Run:    ./lab11-decoy 10000000
 *   Hunt:   mcmini -f ./lab11-decoy 3              (plain: nothing found)
 *           mcmini -m 12 ./lab11-decoy_mcmini 2
 *           mcmini -m 12 --continue-after-data-race ./lab11-decoy_mcmini 2
 */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "../common/ctf.h"

long counter = 0;
int n_iters = 3;

void *worker(void *arg) {
  (void)arg;
  for (int i = 0; i < n_iters; i++)
    counter++;
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc > 1)
    n_iters = atoi(argv[1]);

  pthread_t t1, t2;
  pthread_create(&t1, NULL, worker, NULL);
  pthread_create(&t2, NULL, worker, NULL);
  pthread_join(t1, NULL);
  pthread_join(t2, NULL);

  printf("counter = %ld (expected %ld)\n", counter, 2L * n_iters);
  CTF_ASSERT(counter == 2L * n_iters, 11, 1, 0);
  return 0;
}
