#include <memory.h>
#include <proc.h>

static void *pf = NULL;

void *new_page(size_t nr_page) {
  void *ret = pf;
  pf += nr_page * PGSIZE;
  // 清零新分配的页
  memset(ret, 0, nr_page * PGSIZE);
  return ret;
}

#ifdef HAS_VME
static void *pg_alloc(int n) {
  void *ret = new_page(n / PGSIZE);
  memset(ret, 0, n);
  return ret;
}
#endif

void free_page(void *p) { panic("not implement yet"); }

/* The brk() system call handler. */
int mm_brk(uintptr_t brk) {
#ifdef HAS_VME
  // 初始化 max_brk
  if (current->max_brk == 0) {
    current->max_brk = brk;
    return 0;
  }

  // 如果新的 brk 小于等于当前 max_brk，不需要分配新页
  if (brk <= current->max_brk) {
    return 0;
  }

  // 计算需要映射的页范围
  uintptr_t old_brk_page = ROUNDUP(current->max_brk, PGSIZE);
  uintptr_t new_brk_page = ROUNDUP(brk, PGSIZE);

  // 为新的堆空间分配并映射物理页
  for (uintptr_t va = old_brk_page; va < new_brk_page; va += PGSIZE) {
    void *pa = new_page(1);
    map(&current->as, (void *)va, pa, 0);
  }

  // 更新 max_brk
  current->max_brk = brk;
  return 0;
#else
  // 非分页模式：简单更新 max_brk
  if (current->max_brk == 0) {
    current->max_brk = brk;
  }

  if (brk > current->max_brk) {
    current->max_brk = brk;
  }
  return 0;
#endif
}

void init_mm() {
  pf = (void *)ROUNDUP(heap.start, PGSIZE);
  Log("free physical pages starting from %p", pf);

#ifdef HAS_VME
  vme_init(pg_alloc, free_page);
#endif
}
