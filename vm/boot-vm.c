#include <stdio.h>
#include "common/shell.h"
#include "vm/vm.h"
#include "vm/progs-vm.h"
#include "vm/shell-vm.h"

int main(void) {
  printf("edu-kernel boot for testing VM\n");
  vm_init();
  shell_vm_init();
  progs_vm_init();
  shell_run();
  return 0;
}
