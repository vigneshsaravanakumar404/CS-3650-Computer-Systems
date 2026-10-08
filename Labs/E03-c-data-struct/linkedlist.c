
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

#include "linkedlist.h"

// Complete the function definitions here

// TODO: Complete.
node_t *cons(int data, node_t *list) {
  node_t *node = malloc(sizeof(node_t));
  node->data = data;
  node->next = list;
  return node;
}


// TODO: Complete.
int first(node_t *list) {
  assert(list);
  return list->data;
}

// TODO: Complete.
node_t *rest(node_t *list) {
  assert(list);
  return list->next;
}

// TODO: Complete.
int is_empty(node_t *list) {
  return list == NULL;
}

// TODO: Complete.
void print_list(node_t *list) {
  for (node_t *iter = list; iter != NULL; iter = iter->next) {
    printf("%d\n", iter->data);
  }
}

// TODO: Complete.
void free_list(node_t *list) {
  while (list != NULL) {
    node_t *next = list->next;
    free(list);
    list = next;
  }
}


