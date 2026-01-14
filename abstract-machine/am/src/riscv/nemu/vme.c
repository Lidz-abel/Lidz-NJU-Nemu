#include <am.h>
#include <nemu.h>
#include <klib.h>

static AddrSpace kas = {};
static void* (*pgalloc_usr)(int) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static Area segments[] = {      // Kernel memory mappings
  NEMU_PADDR_SPACE
};

#define USER_SPACE RANGE(0x40000000, 0x80000000)

static inline void set_satp(void *pdir) {
  uintptr_t mode = 1ul << (__riscv_xlen - 1);
  asm volatile("csrw satp, %0" : : "r"(mode | ((uintptr_t)pdir >> 12)));
}

static inline uintptr_t get_satp() {
  uintptr_t satp;
  asm volatile("csrr %0, satp" : "=r"(satp));
  return satp << 12;
}

bool vme_init(void* (*pgalloc_f)(int), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  kas.ptr = pgalloc_f(PGSIZE);

  int i;
  for (i = 0; i < LENGTH(segments); i ++) {
    void *va = segments[i].start;
    for (; va < segments[i].end; va += PGSIZE) {
      map(&kas, va, va, 0);
    }
  }

  set_satp(kas.ptr);
  vme_enable = 1;

  return true;
}

void protect(AddrSpace *as) {
  PTE *updir = (PTE*)(pgalloc_usr(PGSIZE));
  as->ptr = updir;
  as->area = USER_SPACE;
  as->pgsize = PGSIZE;
  // map kernel space
  memcpy(updir, kas.ptr, PGSIZE);
  printf("protect: allocated page directory at 0x%08x\n", (unsigned int)(uintptr_t)updir);
}

void unprotect(AddrSpace *as) {
}

void __am_get_cur_as(Context *c) {
  c->pdir = (vme_enable ? (void *)get_satp() : NULL);
}

void __am_switch(Context *c) {
  if (vme_enable) {
    if (c->pdir != NULL) {
      // Switch to user process address space
      putstr("__am_switch: user pdir=");
      putch('0'); putch('x');
      for (int i = 28; i >= 0; i -= 4) {
        int digit = ((uintptr_t)c->pdir >> i) & 0xF;
        putch(digit < 10 ? '0' + digit : 'a' + digit - 10);
      }
      putch('\n');
      set_satp(c->pdir);
    } else {
      // Switch to kernel address space (for kernel threads)
      putstr("__am_switch: kernel pdir=");
      putch('0'); putch('x');
      for (int i = 28; i >= 0; i -= 4) {
        int digit = ((uintptr_t)kas.ptr >> i) & 0xF;
        putch(digit < 10 ? '0' + digit : 'a' + digit - 10);
      }
      putch('\n');
      set_satp(kas.ptr);
    }
  }
}

void map(AddrSpace *as, void *va, void *pa, int prot) {
  // Get page directory
  PTE *pgdir = (PTE *)as->ptr;
  
  // Extract VPN[1] (bits 31-22) and VPN[0] (bits 21-12)
  uintptr_t vaddr = (uintptr_t)va;
  uintptr_t vpn1 = (vaddr >> 22) & 0x3FF;  // 10 bits
  uintptr_t vpn0 = (vaddr >> 12) & 0x3FF;  // 10 bits
  
  // Debug: print mapping info
  // printf("map: va=0x%08x, pa=0x%08x, pgdir=0x%08x, vpn1=%d, vpn0=%d\n", 
  //        (unsigned int)vaddr, (unsigned int)(uintptr_t)pa, (unsigned int)(uintptr_t)pgdir, vpn1, vpn0);
  
  // Get or create page directory entry
  if ((pgdir[vpn1] & 1) == 0) {  // Check valid bit
    // Allocate new page table
    PTE *pgtab = (PTE *)pgalloc_usr(PGSIZE);
    // Set PDE: (PPN << 10) | V
    // PPN = physical_address >> 12, so we shift left by 10 to get bits [31:10]
    pgdir[vpn1] = (((uintptr_t)pgtab >> 12) << 10) | 1;
    // printf("  Created new page table at 0x%08x, PDE=0x%08x\n", 
    //        (unsigned int)(uintptr_t)pgtab, pgdir[vpn1]);
  }
  
  // Get page table from PDE
  // Extract PPN from PDE (bits [31:10]), then shift left by 12 to get physical address
  PTE *pgtab = (PTE *)(((pgdir[vpn1] >> 10) << 12));
  
  // Set page table entry
  // PTE format: (PPN << 10) | flags
  // Flags: V|R|W|X = 0xF (bits 3-0)
  pgtab[vpn0] = (((uintptr_t)pa >> 12) << 10) | 0xF;  // V=1, R=1, W=1, X=1
}

Context *ucontext(AddrSpace *as, Area kstack, void *entry) {
  // 在内核栈顶部创建 Context 结构
  Context *ctx = (Context *)(kstack.end - sizeof(Context));
  
  // 清零整个上下文结构
  memset(ctx, 0, sizeof(Context));
  
  // 设置程序入口点
  ctx->mepc = (uintptr_t)entry;
  
  // 设置 mstatus，MPP=M-mode (0x1800)
  ctx->mstatus = 0x1800;
  
  // 如果有地址空间，设置页目录
  if (as != NULL) {
    ctx->pdir = as->ptr;
    printf("ucontext: set ctx->pdir = as->ptr = %p\n", as->ptr);
  }
  
  // 用户进程的 np 为 1 (USER) - 为PA4.4预留
  ctx->np = 1;
  
  return ctx;
}
