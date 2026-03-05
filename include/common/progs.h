#pragma once

typedef void (*prog_fn)(int argc, char **argv, int out_fd);

typedef struct {
  char *name;
  prog_fn fn;
  char *help;
} prog_desc_t;

void progs_register_table(prog_desc_t *progs_table);
prog_desc_t *progs_find(char *name);
void progs_print(void);
