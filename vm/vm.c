#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/stat.h>
#include "vm/vm.h"

typedef enum {
  PTE_NONE = 0,
  PTE_PRESENT,
  PTE_SWAPPED
} pte_state_t;

typedef struct {
  pte_state_t state;
  int frame;         // frame index if PRESENT
  int ref;           // CLOCK reference bit
  int swap_off;    // swap slot if SWAPPED, else -1
} pte_t;

typedef struct vm_as {
  char *base;
  pte_t *pt;
} vm_as_t;

typedef struct {
  int vpn;
} frame_owner_t;

typedef struct {
  int faults;
  int ref_faults;
  int mapins;
  int evictions;
  int swap_ins;
  int swap_outs;
} vm_stats_t;


// Global standalone VM address space.
static vm_as_t *g_as = NULL;
static frame_owner_t *g_owner = NULL;
static int g_phys_fd = -1;
static int g_swap_fd = -1;
static unsigned char *g_used = NULL;

static int g_page_size;
static int g_nb_pages;
static int g_nb_frames;
static int g_nb_swap;

static vm_stats_t g_vm_stats;
static int g_vm_trace = 0;
static int g_hand = 0;

/////////////////////////////
// utils
/////////////////////////////

static void ensure_file_size(int fd, int size) {
  struct stat st;
  if (fstat(fd, &st) != 0) { perror("fstat"); exit(1); }
  if (st.st_size < size) {
    if (ftruncate(fd, size) != 0) { perror("ftruncate"); exit(1); }
  }
}

static void trace_msg(const char *msg) {
  if (!g_vm_trace) return;
  write(2, msg, strlen(msg));
}

// when a page is (un)protected for clock algorithm
static void map_protect(int vpn, int prot) {
  char *va = g_as->base + vpn*g_page_size;
  mprotect(va, g_page_size, prot);
}

// when a page is mapped to a frame
static void map_frame(int vpn, int frame) {
  char *va = g_as->base + vpn*g_page_size;
  int off = frame*g_page_size;
  void *r = mmap(va, g_page_size, PROT_READ | PROT_WRITE,
                 MAP_SHARED | MAP_FIXED, g_phys_fd, off);
  if (r == MAP_FAILED) { perror("mmap(MAP_FIXED physmem)"); exit(1); }
}

/////////////////////////////
// initialisation
/////////////////////////////

static void fault_install();

static void as_create() {
  g_as = (vm_as_t*)calloc(1, sizeof(vm_as_t));
  if (!g_as) { perror("calloc(vm_as)"); exit(1); }

  g_as->base = mmap(NULL, g_nb_pages*g_page_size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  if (g_as->base == MAP_FAILED) { perror("mmap(arena)"); exit(1); }

  g_as->pt = (pte_t*)calloc(g_nb_pages, sizeof(pte_t));
  if (!g_as->pt) { perror("calloc(pt)"); exit(1); }

  for (int i = 0; i < g_nb_pages; i++) {
    g_as->pt[i].state = PTE_NONE;
    g_as->pt[i].frame = -1;
    g_as->pt[i].swap_off = -1;
  }
}


static void frame_init() {
  g_owner = (frame_owner_t*)calloc(g_nb_frames, sizeof(frame_owner_t));
  if (!g_owner) { perror("calloc(owner)"); exit(1); }
  
  for (int i=0; i<g_nb_frames; i++) g_owner[i].vpn = -1;

  g_phys_fd = open(PHYS_PATH, O_RDWR | O_CREAT | O_TRUNC, 0644);
  if (g_phys_fd < 0) { perror("open(physmem)"); exit(1); }

  ensure_file_size(g_phys_fd, g_nb_frames*g_page_size);
}

static void swap_init() {
  g_used = (unsigned char*)calloc(g_nb_swap, 1);
  if (!g_used) { perror("calloc(swap bitmap)"); exit(1); }

  g_swap_fd = open(SWAP_PATH, O_RDWR | O_CREAT | O_TRUNC, 0644);
  if (g_swap_fd < 0) { perror("open(swap)"); exit(1); }

  ensure_file_size(g_swap_fd, g_nb_swap*g_page_size);
}


void vm_init(void) {
  g_page_size = VM_PAGE_SZ;
  g_nb_pages = VM_NB_PAGES;
  g_nb_frames = VM_NB_FRAMES;
  g_nb_swap = VM_NB_SWAP;
  memset(&g_vm_stats, 0, sizeof(g_vm_stats));
  frame_init();
  swap_init();
  as_create();
  fault_install();
}

void vm_reset(int nbframes) {
    free(g_owner); close(g_phys_fd);
    free(g_used); close(g_swap_fd);
    munmap(g_as->base, g_nb_pages*g_page_size); free(g_as->pt); free(g_as);
    g_nb_frames = nbframes;
    g_hand = 0;
    memset(&g_vm_stats, 0, sizeof(g_vm_stats));
    frame_init();
    swap_init();
    as_create();
}

char *vm_base_address() {
  return g_as->base;
}

/////////////////////////////
// swap
/////////////////////////////

int swap_alloc_page(void) {
  for (int i = 0; i < g_nb_swap; i++) {
    if (!g_used[i]) { g_used[i] = 1; return i; }
  }
  fprintf(stderr, "swap full\n");
  exit(1);
}

void swap_free_page(int page) {
  if (page < 0) return;
  if (page < g_nb_swap) g_used[page] = 0;
}

void swap_read_page(int page, void *dst) {
  int off = page*g_page_size;
  int n = pread(g_swap_fd, dst, g_page_size, off);
  if (n != g_page_size) { perror("pread(swap)"); exit(1); }
}

void swap_write_page(int page, void *src) {
  int off = page*g_page_size;
  int n = pwrite(g_swap_fd, src, g_page_size, off);
  if (n != g_page_size) { perror("pwrite(swap)"); exit(1); }
}

/////////////////////////////
// paging
/////////////////////////////

static void evict_frame(int frame) {
  frame_owner_t fo = g_owner[frame];
  if (fo.vpn == -1) return;

  pte_t *pte = &g_as->pt[fo.vpn];
  g_vm_stats.evictions++;

  if (pte->swap_off == -1) pte->swap_off = swap_alloc_page();

  char *va = g_as->base + fo.vpn*g_page_size;
  map_protect(fo.vpn, PROT_READ);
  swap_write_page(pte->swap_off, va);
  map_protect(fo.vpn, PROT_NONE);

  g_vm_stats.swap_outs++;
  pte->state = PTE_SWAPPED;
  
  pte->frame = -1;
  pte->ref = 0;
  g_owner[frame].vpn = -1;
}

static int alloc_free_frame() {
  // Free frame first.
  for (int i = 0; i < g_nb_frames; i++)
    if (g_owner[i].vpn == -1) return i;
  return -1;
}

static int alloc_replace() {
  // CLOCK replacement.
  for (;;) {
    frame_owner_t fo = g_owner[g_hand];
    pte_t *pte = &g_as->pt[fo.vpn];

    if (pte->ref == 0) {
      int victim = g_hand;
      evict_frame(victim);
      g_hand = (g_hand + 1) % g_nb_frames;
      return victim;
    }

    // Second chance: clear ref and protect so next access faults.
    pte->ref = 0;
    map_protect(fo.vpn, PROT_NONE);
    g_hand = (g_hand + 1) % g_nb_frames;
  }
}

static void on_segv(int sig, siginfo_t *si, void *uctx_void) {
  (void)uctx_void;
  if (sig != SIGSEGV) return;

  char *addr = (char *)si->si_addr;
  char *base = g_as->base;

  if (addr < base || addr >= base + g_nb_pages*g_page_size)
      { fprintf(stderr, "FATAL: segfault outside VM arena\n"); exit(1); }

  int vpn = (int)((addr - base) / g_page_size);
  pte_t *pte = &g_as->pt[vpn];

  g_vm_stats.faults++;

  // TODO(1): Handle the "reference fault" case.
  // Condition: pte->state == PTE_PRESENT.
  // Meaning: the page is in RAM, but it is currently protected (PROT_NONE)
  //          to simulate the hardware reference bit for CLOCK.
  //
  // Required actions:
  //   - increment g_vm_stats.ref_faults (stats)
  //   - set pte->ref = 1
  //   - unprotect the page so the faulting instruction can proceed using map_protect()
  //   - return (fault handled)
  //

  // TODO(2): Select a physical frame to host this virtual page.
  // Cases:
  //   - Try alloc_free_frame() first; if it fails, call alloc_replace().
  //   - Otherwise, run the replacement policy to obtain a victim frame.
  //
  // Required actions:
  //   - call alloc_free_frame() or alloc_replace()
  //   - store the chosen frame index in a local variable "frame"
  //

  // TODO(3): Map the virtual page 'vpn' onto the chosen physical frame.
  // Required actions:
  //   - call map_frame()
  //   - increment g_vm_stats.mapins (stats)

  
  // TODO(4): Fill the newly mapped page contents.
  // Compute a pointer "va" to the start of virtual page vpn
  //
  // Cases:
  //   - If the page was swapped out (pte->state == PTE_SWAPPED):
  //       read it from swap into memory using swap_read_page()
  //       increment g_vm_stats.swap_ins (stats)
  //   - Else (pte->state == PTE_NONE):
  //       zero-fill the page with memset()
  //

  // TODO(5): Commit the page table and frame ownership metadata.
  // Required actions:
  //   - update pte->state
  //   - update pte->frame
  //   - set pte->ref = 1
  //   - update g_owner[frame]   (frame now belongs to this vpn)
  //
  // Finally: protect the page again to track future references for CLOCK using map_protect()

}

static void fault_install(void) {
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_sigaction = on_segv;
  sigemptyset(&sa.sa_mask);
  sigaddset(&sa.sa_mask, SIGSEGV);
  sa.sa_flags = SA_SIGINFO | SA_RESTART;

  if (sigaction(SIGSEGV, &sa, NULL) != 0) {
    perror("sigaction(SIGSEGV)");
    exit(1);
  }
}

/////////////////////////////
// stat
/////////////////////////////

void vm_set_trace(int on) { g_vm_trace = (on != 0); }

void vm_stats_print(int out_fd) {
  char buf[512];
  int n = snprintf(buf, sizeof(buf),
    "VM stats\n"
    "  arena:   %d MiB (%d pages)\n"
    "  frames:  %d\n"
    "  swap:    %d pages\n"
    "  faults:  %d (ref-faults: %d)\n"
    "  map-ins: %d\n"
    "  evict:   %d\n"
    "  swap-in: %d\n"
    "  swap-out:%d\n"
    "  trace:   %s\n",
    g_nb_pages*g_page_size / (1024*1024), g_nb_pages,
    g_nb_frames,
    g_nb_swap,
    g_vm_stats.faults, g_vm_stats.ref_faults,
    g_vm_stats.mapins,
    g_vm_stats.evictions,
    g_vm_stats.swap_ins,
    g_vm_stats.swap_outs,
    g_vm_trace ? "on" : "off"
  );
  if (n < 0) return;
  (void)!write(out_fd, buf, n);
}

void vm_pt_print(int out_fd, int max_lines) {
  if (max_lines <= 0) max_lines = 64;

  char line[256];
  int printed = 0;
  for (int i = 0; i < g_nb_pages && printed < max_lines; i++) {
    pte_t *p = &g_as->pt[i];
    const char *st = (p->state == PTE_NONE) ? "NONE" :
                     (p->state == PTE_PRESENT) ? "PRES" : "SWAP";
    int n = snprintf(line, sizeof(line),
      "vpn=%-4d state=%s frame=%-3d ref=%d swap=%d\n",
      i, st, p->frame, p->ref, p->swap_off);
    if (n > 0) write(out_fd, line, n);
    printed++;
  }
}
