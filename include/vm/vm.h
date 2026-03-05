#pragma once

#define VM_PAGE_SZ      4096
#define VM_NB_PAGES    (16 * 1024)
#define VM_NB_FRAMES   256
#define VM_NB_SWAP   (VM_NB_PAGES * 2)

#define PHYS_PATH "phys.bin"
#define SWAP_PATH "swap.bin"


void vm_init(void);
char *vm_base_address();

// Stats / debugging
void vm_stats_print(int out_fd);
void vm_pt_print(int out_fd, int max_lines);
void vm_set_trace(int on);
void vm_reset(int nframes);
