/*
 * McMini Principles -- Part 3 (Counting), Lab 5: "The Doorman"
 *
 * Three philosophers, three forks.  Everyone knows the naive solution can
 * deadlock, and so this version hires a doorman: a counting semaphore that
 * limits how many philosophers may sit at the table at once.
 *
 *   Build:  make lab05-doorman
 *   Hunt:   mcmini -f ./lab05-doorman
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdio.h>

#define N 3

pthread_mutex_t fork_lock[N];
sem_t doorman;                       /* limits how many may sit down */
int meals[N];

void *philosopher(void *arg) {
  int i = (int)(intptr_t)arg;
  int left = i, right = (i + 1) % N;

  sem_wait(&doorman);                /* ask the doorman for a seat */
  pthread_mutex_lock(&fork_lock[left]);
  pthread_mutex_lock(&fork_lock[right]);
  meals[i]++;                        /* eat */
  pthread_mutex_unlock(&fork_lock[right]);
  pthread_mutex_unlock(&fork_lock[left]);
  sem_post(&doorman);                /* leave the table */
  return NULL;
}

int main(void) {
  pthread_t t[N];
  for (int i = 0; i < N; i++)
    pthread_mutex_init(&fork_lock[i], NULL);
  sem_init(&doorman, 0, N);          /* one seat per philosopher */

  for (int i = 0; i < N; i++)
    pthread_create(&t[i], NULL, philosopher, (void *)(intptr_t)i);
  for (int i = 0; i < N; i++)
    pthread_join(t[i], NULL);
  printf("everyone ate: %d %d %d\n", meals[0], meals[1], meals[2]);
  return 0;
}
