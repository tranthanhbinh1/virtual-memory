CC=gcc
CFLAGS=-std=c11 -O0 -g -Wall -Wextra -Iinclude -D_GNU_SOURCE

COMMON_SRC=common/util.c common/list.c common/shell.c common/progs.c

SCHED_SRC=sched/boot-sched.c sched/term.c sched/shell-sched.c sched/progs-sched.c sched/timer.c

VM_SRC=vm/boot-vm.c vm/vm.c vm/shell-vm.c vm/progs-vm.c

# Choose which task implementation to compile for ksh-sched
#   make SCHED_IMPL=preempt   (default)
#   make SCHED_IMPL=nopreempt
SCHED_IMPL ?= preempt

ifeq ($(SCHED_IMPL),nopreempt)
  SCHED_TASK=sched/task-nopreempt.c
else
  SCHED_TASK=sched/task-preempt.c
endif

SCHED_BUILD=$(SCHED_SRC) $(SCHED_TASK)

all: ksh-vm
#all: ksh-sched ksh-vm

ksh-sched: $(COMMON_SRC) $(SCHED_BUILD)
	$(CC) $(CFLAGS) -o $@ $^

ksh-vm: $(COMMON_SRC) $(VM_SRC)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -rf ksh-sched ksh-vm tasklogs *.bin
