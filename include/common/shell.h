#pragma once

typedef int (*cmd_fn)(int argc, char **argv);

typedef struct {
  char *name;
  cmd_fn fn;
  char *help;
} cmd_t;

void shell_register_table(cmd_t *cmds_table);
void shell_run(void);
