/*
 * McMini Principles -- Part 1 (Atomicity), Lab 1: "Split Personality"
 *
 * Alice deposits $100 and Bob deposits $50 into a shared account.  Every
 * single access to `balance` is protected by the account lock.  The bank
 * insists that the final balance is always $150.
 *
 * There are TWO flags hidden in this program.
 *
 *   Build:  make lab01-split-personality
 *   Run:    for i in $(seq 1000); do ./lab01-split-personality; done | sort | uniq -c
 *   Hunt:   mcmini -f ./lab01-split-personality
 */
#include <pthread.h>
#include <stdio.h>
#include "../common/ctf.h"

pthread_mutex_t account_lock;
int balance = 0;                 /* protected by account_lock */

static int read_balance(void) {
  pthread_mutex_lock(&account_lock);
  int b = balance;
  pthread_mutex_unlock(&account_lock);
  return b;
}

static void write_balance(int b) {
  pthread_mutex_lock(&account_lock);
  balance = b;
  pthread_mutex_unlock(&account_lock);
}

static void deposit(int amount) {
  int b = read_balance();
  b = b + amount;                /* imagine currency conversion, fees, ... */
  write_balance(b);
}

void *alice(void *arg) { (void)arg; deposit(100); return NULL; }
void *bob(void *arg)   { (void)arg; deposit(50);  return NULL; }

int main(void) {
  pthread_t a, b;
  pthread_mutex_init(&account_lock, NULL);
  pthread_create(&a, NULL, alice, NULL);
  pthread_create(&b, NULL, bob, NULL);
  pthread_join(a, NULL);
  pthread_join(b, NULL);

  printf("final balance: $%d\n", balance);
  CTF_ASSERT(balance == 150, 1, balance, 0);
  return 0;
}
