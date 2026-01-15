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
  // pcb[0]: NTerm (前台程序1)
  // pcb[1]: Flappy Bird (前台程序2)
  // pcb[2]: NSlider (前台程序3)
  // pcb[3]: hello (后台程序)
  char *argv[] = {NULL};
  char *envp[] = {NULL};
  
  context_uload(&pcb[0], "/bin/nterm", argv, envp);
  context_uload(&pcb[1], "/bin/bird", argv, envp);
  context_uload(&pcb[2], "/bin/nslider", argv, envp);
  context_uload(&pcb[3], "/bin/hello", argv, envp);
  
  // 默认前台程序是NTerm
  fg_pcb = &pcb[0];
  
  Log("Loaded 4 processes: NTerm, Bird, NSlider, hello");
  Log("Default foreground: NTerm (press F1/F2/F3 to switch)");
}

// 调度函数
Context *schedule(Context *prev) {
  // 保存当前进程的上下文
  current->cp = prev;

  if (current == &pcb_boot) {
    current = fg_pcb;
  } else if (current == fg_pcb) {
    // 从前台程序切换到hello
    current = &pcb[3];
  } else {
    // 从hello切换回前台程序
    current = fg_pcb;
  }
  
  return current->cp;
}

void context_kload(PCB *pcb, void (*func)(void *), void *arg) {
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;

  pcb->cp = kcontext(kstack, func, arg);
}