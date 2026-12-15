/*
 * McMini Principles -- Part 3 (Counting), Lab 6: "Full House"
 *
 * The textbook bounded buffer, built from three semaphores:
 *     mutex        (binary semaphore protecting the buffer)
 *     empty_slots  (counts free slots)
 *     full_slots   (counts filled slots)
 * Every semaphore is used.  Every wait has a matching post.  And yet...
 *
 *   Build:  make lab06-full-house
 *   Hunt:   mcmini -f ./lab06-full-house
 *   Args:   ./lab06-full-house [items]       (default 2; buffer holds 2)
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>

#define CAP 2

int buf[CAP];
int in = 0, out = 0;
sem_t mutex, empty_slots, full_slots;
int nitems = 2;

static void put(int x) {
  sem_wait(&mutex);
  sem_wait(&empty_slots);
  buf[in] = x;
  in = (in + 1) % CAP;
  sem_post(&mutex);
  sem_post(&full_slots);
}

static int get(void) {
  sem_wait(&mutex);
  sem_wait(&full_slots);
  int x = buf[out];
  out = (out + 1) % CAP;
  sem_post(&mutex);
  sem_post(&empty_slots);
  return x;
}

void *producer(void *arg) {
  (void)arg;
  for (int i = 1; i <= nitems; i++)
    put(i);
  return NULL;
}

void *consumer(void *arg) {
  (void)arg;
  int sum = 0;
  for (int i = 1; i <= nitems; i++)
    sum += get();
  printf("consumer: sum = %d\n", sum);
  return NULL;
}

int main(int argc, char *argv[]) {
  if (argc > 1)
    nitems = atoi(argv[1]);
  sem_init(&mutex, 0, 1);
  sem_init(&empty_slots, 0, CAP);
  sem_init(&full_slots, 0, 0);

  pthread_t p, c;
  pthread_create(&p, NULL, producer, NULL);
  pthread_create(&c, NULL, consumer, NULL);
  pthread_join(p, NULL);
  pthread_join(c, NULL);
  return 0;
}
