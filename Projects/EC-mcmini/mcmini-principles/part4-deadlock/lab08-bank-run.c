/*
 * McMini Principles -- Part 4 (Deadlock), Lab 8 (ADVANCED): "Bank Run"
 * Tools: mcmini, mcmini-gdb
 *
 * The bank learned from the auditor fiasco (Lab 2).  This version has a
 * clever deadlock-avoidance policy: a transfer always locks the RICHER of
 * the two accounts first.  Since every teller agrees on which account is
 * richer, the argument goes, every teller locks in the same order, and so
 * there can be no cycle.
 *
 * Three tellers each perform one transfer.  The program deadlocks only in
 * a narrow window, and the McMini trace will show you WHAT happened but
 * not WHY.  For the why, you will need mcmini-gdb: inspect each blocked
 * teller's local variables, then step back in time to the moment each
 * one made its decision.
 *
 *   Build:  make lab08-bank-run
 *   Hunt:   mcmini -f ./lab08-bank-run
 *   Dig:    mcmini-gdb -f ./lab08-bank-run
 */
#include <pthread.h>
#include <stdio.h>

#define NACCT 3

struct job { int from, to, amount; };

pthread_mutex_t acct_lock[NACCT];
int balance[NACCT] = {50, 40, 100};  /* balance[i] protected by acct_lock[i] */

static void transfer(int from, int to, int amount) {
  /* Deadlock avoidance: lock the richer account first. */
  int first = from, second = to;
  if (balance[to] > balance[from]) {
    first = to;
    second = from;
  }
  pthread_mutex_lock(&acct_lock[first]);
  pthread_mutex_lock(&acct_lock[second]);
  balance[from] -= amount;
  balance[to] += amount;
  pthread_mutex_unlock(&acct_lock[second]);
  pthread_mutex_unlock(&acct_lock[first]);
}

void *teller(void *arg) {
  struct job *j = arg;
  transfer(j->from, j->to, j->amount);
  return NULL;
}

int main(void) {
  static struct job jobs[3] = {
      {0, 1, 10},     /* McMini thread 1: "P" moves $10 from acct 0 to 1 */
      {1, 0, 5},      /* McMini thread 2: "Q" moves $5  from acct 1 to 0 */
      {2, 1, 20},     /* McMini thread 3: "R" moves $20 from acct 2 to 1 */
  };
  pthread_t t[3];
  for (int i = 0; i < NACCT; i++)
    pthread_mutex_init(&acct_lock[i], NULL);
  for (int i = 0; i < 3; i++)
    pthread_create(&t[i], NULL, teller, &jobs[i]);
  for (int i = 0; i < 3; i++)
    pthread_join(t[i], NULL);
  printf("balances: %d %d %d (total %d)\n", balance[0], balance[1],
         balance[2], balance[0] + balance[1] + balance[2]);
  return 0;
}
