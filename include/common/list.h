#pragma once

typedef struct list_node {
  void *data;
  struct list_node *next;
} list_node_t;

void list_push(list_node_t **head, list_node_t **tail, void *data);
void *list_pop(list_node_t **head, list_node_t **tail);
void list_clear(list_node_t **head, list_node_t **tail);
