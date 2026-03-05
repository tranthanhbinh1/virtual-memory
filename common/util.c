#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "common/util.h"

char *xstrdup(char *s) {
  size_t n = strlen(s) + 1;
  char *p = (char*)malloc(n);
  if (!p) { perror("malloc"); exit(1); }
  memcpy(p, s, n);
  return p;
}

char **dup_argv(int argc, char **argv) {
  char **out = (char**)calloc((size_t)argc + 1, sizeof(char*));
  if (!out) { perror("calloc"); exit(1); }
  for (int i = 0; i < argc; i++) out[i] = xstrdup(argv[i]);
  out[argc] = NULL;
  return out;
}

void free_argv(int argc, char **argv) {
  if (!argv) return;
  for (int i = 0; i < argc; i++) free(argv[i]);
  free(argv);
}
