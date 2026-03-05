#pragma once
#include <ucontext.h>
#include <stddef.h>

#include "common/progs.h"

typedef enum {
  T_READY,
  T_RUNNING,
  T_YIELD,
  T_ZOMBIE
} tstate_t;

typedef struct task {
  int tid;
  char name[16];
  tstate_t state;

  ucontext_t ctx;
  void *stack;
  size_t stack_sz;

  int argc;
  char **argv;

  int term_pid;
  int out_fd;

  struct task *next;
} task_t;

void task_init(void);

int  task_spawn(char *name, prog_fn fn, int argc, char **argv);

void task_yield(void);

void task_schedule(ucontext_t *uctx);

void task_exit(void);

void task_run_until_idle(void);

void task_reap(void);

void task_delay(unsigned long seconds);

void task_writef(int fd, char *fmt, ...);
