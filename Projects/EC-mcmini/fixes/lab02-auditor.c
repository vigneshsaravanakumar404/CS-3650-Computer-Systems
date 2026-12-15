/*
 * McMini Principles -- Part 1 (Atomicity), Lab 2 (ADVANCED): "The Auditor"
 * Tools: mcmini, mcmini-gdb
 *
 * Three accounts hold $100 each, and so the bank always holds $300.  Two
 * tellers move money between accounts.  An auditor adds up the balances.
 *
 *  - Every account has its own lock.
 *  - Every read and every write of a balance happens under that lock.
 *  - Transfers lock both accounts in index order, and so there is no deadlock.
 *
 * And yet the auditor sometimes reports that the bank holds the wrong
 * amount of money.  There are THREE different wrong totals, and each one
 * is a different flag.  The last one is very hard to reach without
 * steering McMini and inspecting the run in mcmini-gdb.
 *
 *   Build:  make lab02-auditor
 *   Hunt:   mcmini -f ./lab02-auditor
 *   Dig:    mcmini-gdb -f ./lab02-auditor
 */
#include <pthread.h>
#include <stdio.h>
#if __has_include("../common/ctf.h")
#include "../common/ctf.h"
#else
#include <assert.h>
#define CTF_ASSERT(cond, chal, a, b) assert(cond)
#endif

#define NACCT 3
#define TOTAL 300

pthread_mutex_t acct_lock[NACCT];
int balance[NACCT] = {100, 100, 100};    /* balance[i] protected by acct_lock[i] */

static void transfer(int from, int to, int amount) {
  int lo = from < to ? from : to;
  int hi = from < to ? to : from;
  pthread_mutex_lock(&acct_lock[lo]);    /* always lock in index order */
  pthread_mutex_lock(&acct_lock[hi]);
  balance[from] -= amount;
  balance[to] += amount;
  pthread_mutex_unlock(&acct_lock[hi]);
  pthread_mutex_unlock(&acct_lock[lo]);
}

void *teller1(void *arg) { (void)arg; transfer(0, 2, 30); return NULL; }
void *teller2(void *arg) { (void)arg; transfer(2, 1, 20); return NULL; }

void *auditor(void *arg) {
  (void)arg;
  int seen[NACCT];
  int total = 0;
  for (int i = 0; i < NACCT; i++)
    pthread_mutex_lock(&acct_lock[i]);
  for (int i = 0; i < NACCT; i++) {
    seen[i] = balance[i];
    total += seen[i];
  }
  for (int i = NACCT - 1; i >= 0; i--)
    pthread_mutex_unlock(&acct_lock[i]);
  printf("auditor: %d + %d + %d = %d\n", seen[0], seen[1], seen[2], total);
  CTF_ASSERT(total == TOTAL, 2, total, 0);
  return NULL;
}

int main(void) {
  pthread_t t1, t2, a;
  for (int i = 0; i < NACCT; i++)
    pthread_mutex_init(&acct_lock[i], NULL);

  pthread_create(&t1, NULL, teller1, NULL);   /* McMini thread 1 */
  pthread_create(&t2, NULL, teller2, NULL);   /* McMini thread 2 */
  pthread_create(&a, NULL, auditor, NULL);    /* McMini thread 3 */
  pthread_join(t1, NULL);
  pthread_join(t2, NULL);
  pthread_join(a, NULL);
  return 0;
}
