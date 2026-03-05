#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "common/progs.h"
#include "vm/progs-vm.h"
#include "vm/vm.h"

static void sleep_ms(int ms) {
  struct timespec ts;
  ts.tv_sec = ms / 1000;
  ts.tv_nsec = (long)(ms % 1000) * 1000000L;
  nanosleep(&ts, NULL);
}

static void prog_vmtouch(int argc, char **argv, int out_fd) {
  int np = (argc >= 2) ? atoi(argv[1]) : 128;
  int delay = (argc >= 3) ? atoi(argv[2]) : 10;
  if (np < 1) np = 1;

  char *p = (char *)vm_base_address();

  for (int i = 0; i < np; i++) {
    p[i*VM_PAGE_SZ] = (char)('A' + (i % 26));
    sleep_ms(delay);
  }
  dprintf(out_fd, "done.\n");
}

static void prog_vmseq(int argc, char **argv, int out_fd) {
  (void)out_fd;
  int np = (argc >= 2) ? atoi(argv[1]) : 128;
  int it = (argc >= 3) ? atoi(argv[2]) : 4;
  if (np < 1) np = 1;
  if (it < 1) it = 1;

  char *p = (char *)vm_base_address();
  for (int k = 0; k < it; k++) {
    for (int i = 0; i < np; i++) {
      p[i*VM_PAGE_SZ] += 1;
    }
  }
  dprintf(1, "done.\n");
}

static void prog_vmrand(int argc, char **argv, int out_fd) {
  (void)out_fd;
  int np = (argc >= 2) ? atoi(argv[1]) : 128;
  int it = (argc >= 3) ? atoi(argv[2]) : 4;
  if (np < 1) np = 1;
  if (it < 1) it = 1;

  char *p = (char *)vm_base_address();
  srand(12345);
  for (int k = 0; k < it*np; k++) {
    int i = rand() % np;
    p[i*VM_PAGE_SZ] += 1;
  }
  dprintf(1, "done.\n");
}

static void prog_vmstride(int argc, char **argv, int out_fd) {
  (void)out_fd;
  int np = (argc >= 2) ? atoi(argv[1]) : 128;
  int stride = (argc >= 3) ? atoi(argv[2]) : 32;
  int it = (argc >= 4) ? atoi(argv[3]) : 4;
  if (np < 1) np = 1;
  if (stride < 1) stride = 1;

  char *p = (char *)vm_base_address();
  int idx = 0;
  for (int k = 0; k < it*np; k++) {
    p[idx*VM_PAGE_SZ] += 1;
    idx = (idx + stride) % np;
  }
  dprintf(1, "done.\n");
}

static void prog_vmthrash(int argc, char **argv, int out_fd) {
  (void)out_fd;
  int np = (argc >= 2) ? atoi(argv[1]) : 1024;
  if (np < 1) np = 1;

  char *p = (char *)vm_base_address();
  srand(1);
  dprintf(1, "thrashing... (Ctrl+C to stop)\n");
  for (;;) {
    int i = rand() % np;
    p[i*VM_PAGE_SZ] += 1;
  }
}

static prog_desc_t progs_vm_table[] = {
  {"vmtouch", prog_vmtouch,  "vmtouch <npages> [delay_ms] : touch pages sequentially"},
  {"vmseq",   prog_vmseq,    "vmseq <npages> [iters]      : sequential scan"},
  {"vmrand",  prog_vmrand,   "vmrand <npages> [iters]     : random accesses"},
  {"vmstride",prog_vmstride, "vmstride <npages> <stride> [iters] : stride pattern"},
  {"vmthrash",prog_vmthrash, "vmthrash <npages>           : working set > frames"},
  {NULL, NULL, NULL}
};

void progs_vm_init() {
  progs_register_table(progs_vm_table);
}
