/* McMini Principles, Lab 0 (fixed): both threads lock in the same order. */
#include <pthread.h>
#include <stdio.h>

pthread_mutex_t lock_a = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t lock_b = PTHREAD_MUTEX_INITIALIZER;
int a_owner = -1;    /* McMini id of the thread holding lock_a, or -1 */
int b_owner = -1;    /* McMini id of the thread holding lock_b, or -1 */

void *child(void *arg) {
  (void)arg;
  pthread_mutex_lock(&lock_a);       /* FIX: lock_a first, like main */
  a_owner = 1;
  pthread_mutex_lock(&lock_b);
  b_owner = 1;
  printf("child: I have both locks.\n");
  b_owner = -1;
  pthread_mutex_unlock(&lock_b);
  a_owner = -1;
  pthread_mutex_unlock(&lock_a);
  return NULL;
}

int main(void) {
  pthread_t t;
  pthread_create(&t, NULL, child, NULL);
  pthread_mutex_lock(&lock_a);
  a_owner = 0;
  pthread_mutex_lock(&lock_b);
  b_owner = 0;
  printf("main: I have both locks.\n");
  b_owner = -1;
  pthread_mutex_unlock(&lock_b);
  a_owner = -1;
  pthread_mutex_unlock(&lock_a);
  pthread_join(t, NULL);
  printf("*** Done.\n");
  return 0;
}
