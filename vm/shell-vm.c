#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common/shell.h"
#include "common/progs.h"
#include "vm/shell-vm.h"
#include "vm/vm.h"

static cmd_t cmds_vm_table[];

static int cmd_help(int argc, char **argv) {
  (void)argc; (void)argv;
  puts("commands:");
  for (int i = 0; cmds_vm_table[i].name; i++) puts(cmds_vm_table[i].help);
  return 0;
}

static int cmd_progs(int argc, char **argv) {
  (void)argc; (void)argv;
  puts("available programs:");
  progs_print();
  return 0;
}

static int cmd_run(int argc, char **argv) {
  if (argc < 2) {
    puts("usage: run <prog> [args...]");
    return 0;
  }
  prog_desc_t *p = progs_find(argv[1]);
  if (!p) {
    dprintf(1, "unknown program: %s\n", argv[1]);
    return 0;
  }
  // argv for program: argv[0]=progname
  int pargc = argc - 1;
  char **pargv = &argv[1];
  p->fn(pargc, pargv, 1);
  return 0;
}

static int cmd_vmstat(int argc, char **argv) {
  (void)argc; (void)argv;
  vm_stats_print(1);
  return 0;
}

static int cmd_vminfo(int argc, char **argv) {
  int n = 64;
  if (argc >= 2) n = atoi(argv[1]);
  vm_pt_print(1, n);
  return 0;
}

static int cmd_vmtrace(int argc, char **argv) {
  if (argc < 2) {
    puts("usage: vmtrace on|off");
    return 0;
  }
  if (!strcmp(argv[1], "on")) vm_set_trace(1);
  else if (!strcmp(argv[1], "off")) vm_set_trace(0);
  else puts("usage: vmtrace on|off");
  return 0;
}

static int cmd_exit(int argc, char **argv) {
  (void)argc; (void)argv;
  return 1;
}

static int cmd_reset(int argc, char **argv) {
  int n = 256;
  if (argc >= 2) n = atoi(argv[1]);
  vm_reset(n);
  return 0;
}

static cmd_t cmds_vm_table[] = {
  {"help",    cmd_help,    "help                     : show help"},
  {"progs",   cmd_progs,   "progs                    : list programs"},
  {"run",     cmd_run,     "run <prog> [args...]     : run program in current process"},
  {"vmstat",  cmd_vmstat,  "vmstat                   : show VM stats"},
  {"vmreset", cmd_reset,   "vmreset                  : reset memory (nb frames)"},
  {"vminfo",  cmd_vminfo,  "vminfo [n]               : dump page table (first n)"},
  {"vmtrace", cmd_vmtrace, "vmtrace on|off           : enable/disable VM trace"},
  {"exit",    cmd_exit,    "exit                     : quit"},
  {NULL, NULL, NULL}
};

void shell_vm_init() {
  shell_register_table(cmds_vm_table);
}
