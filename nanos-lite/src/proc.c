#include <proc.h>

#define MAX_NR_PROC 4

extern void naive_uload(PCB *pcb, const char *filename);
extern void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]);

void context_kload(PCB *pcb, void (*func)(void *), void *arg); 

PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;
PCB *fg_pcb = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

void set_fg_pcb(PCB *pcb) {
  fg_pcb = pcb;
  Log("Switched foreground program to PCB %d", (int)(pcb - &pcb[0]));
}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%s' for the %dth time!",
        (char *)arg, j);
    j++;
    yield();
  }
}

void init_proc() {
  switch_boot_pcb();

  Log("Initializing processes...");
  // pcb[0]: 仙剑奇侠传 (前台程序1) - 按F1切换
  // pcb[1]: Flappy Bird (前台程序2) - 按F2切换
  // pcb[2]: Menu (前台程序3) - 按F3切换 
  // pcb[3]: hello (后台程序)
  char *argv[] = {NULL};
  char *envp[] = {NULL};
  
  context_uload(&pcb[0], "/bin/pal", argv, envp);     // 仙剑奇侠传
  context_uload(&pcb[1], "/bin/bird", argv, envp);
  context_uload(&pcb[2], "/bin/menu", argv, envp);   //我们展示menu
  context_uload(&pcb[3], "/bin/hello", argv, envp);
  
  // ========== 修改开始 ==========
  // 默认前台程序是仙剑奇侠传
  // ========== 修改结束 ==========
  fg_pcb = &pcb[0];
  
  Log("Loaded 4 processes: PAL, Bird, Menu, hello");
  Log("Default foreground: PAL (press F1/F2/F3 to switch)");
}

Context *schedule(Context *prev) {
  // 保存当前进程的上下文
  current->cp = prev;

  int current_idx = -1;
  if (current == &pcb_boot) {
    current_idx = -1;  // boot进程
  } else {
    current_idx = current - &pcb[0];  // 计算pcb数组索引
  }
  
  int fg_idx = fg_pcb - &pcb[0];
  
  if (current_idx == -1) {
    current = fg_pcb;
  } else if (current_idx == fg_idx) {
    current = &pcb[3];
  } else {
    current = fg_pcb;
  }
  
  Log("[schedule] prev_idx=%d, fg_idx=%d, next_idx=%d", 
      current_idx, fg_idx, (int)(current - &pcb[0]));
  
  return current->cp;
}

void context_kload(PCB *pcb, void (*func)(void *), void *arg) {
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;

  pcb->cp = kcontext(kstack, func, arg);
}