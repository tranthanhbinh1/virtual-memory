#include "common/shell.h"
#include <stdio.h>
#include <string.h>

static cmd_t *g_cmds;

void shell_register_table(cmd_t *cmds_table) {
  g_cmds = cmds_table;
}

static int parse(char *line, char **argv, int max) {
  int argc = 0;
  while (*line && argc < max) {
    while (*line == ' ' || *line == '\t') line++;
    if (!*line) break;
    argv[argc++] = line;
    while (*line && *line != ' ' && *line != '\t' && *line != '\n')
      line++;
    if (*line) *line++ = 0;
  }
  return argc;
}

void shell_run(void) {
  char line[256];
  char *argv[32];
  for (;;) {
    printf("ksh> ");
    fflush(stdout);
    if (!fgets(line, sizeof(line), stdin)) return;
    int argc = parse(line, argv, 32);
    if (argc == 0) continue;
    int handled = 0;
    for (int i = 0; g_cmds[i].name; i++) 
      if (!strcmp(argv[0], g_cmds[i].name)) {
        handled = 1;
        int quit = g_cmds[i].fn(argc, argv);
        if (quit) return;
        break;
      }
    if (!handled) printf("unknown command\n");
  }
}
