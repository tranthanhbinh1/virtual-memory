#include "common/list.h"
#include <stdlib.h>

void list_push(list_node_t **head, list_node_t **tail, void *data) {
  list_node_t *n = (list_node_t*)malloc(sizeof(*n));
  if (!n) return;
  n->data = data;
  n->next = NULL;
  if (*tail) (*tail)->next = n;
  else *head = n;
  *tail = n;
}

void *list_pop(list_node_t **head, list_node_t **tail) {
  if (!*head) return NULL;
  list_node_t *n = *head;
  void *data = n->data;
  *head = n->next;
  if (!*head) *tail = NULL;
  free(n);
  return data;
}

void list_clear(list_node_t **head, list_node_t **tail) {
  while (list_pop(head, tail) != NULL) {}
}
