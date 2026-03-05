#include "common/progs.h"
#include <stdio.h>
#include <string.h>

static prog_desc_t *g_progs;

void progs_register_table(prog_desc_t *progs_table) {
  g_progs = progs_table;
}

prog_desc_t *progs_find(char *name) {
  for (int i = 0; g_progs[i].name; i++)
    if (!strcmp(name, g_progs[i].name)) return &g_progs[i];
  return NULL;
}

void progs_print(void) {
  for (int i = 0; g_progs[i].name; i++)
    printf("%-12s - %s\n", g_progs[i].name, g_progs[i].help ? g_progs[i].help : "");
}
