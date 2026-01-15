#include <proc.h>

#define MAX_NR_PROC 4

// ============================================================================
// 关键点：这里必须有函数声明！必须在 init_proc 之前！
// ============================================================================
extern void naive_uload(PCB *pcb, const char *filename);
extern void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]);

//这就是你缺失的那一行声明：
void context_kload(PCB *pcb, void (*func)(void *), void *arg); 

// PA4.5: 将pcb数组导出，以便device.c可以访问
PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;

// PA4.5: 前台程序管理
// fg_pcb指向当前前台程序，与hello程序(pcb[3])分时运行
PCB *fg_pcb = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

// PA4.5: 切换前台程序
void set_fg_pcb(PCB *pcb) {
  fg_pcb = pcb;
  Log("Switched foreground program to PCB %d", (int)(pcb - &pcb[0]));
}

// 线程函数
void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%s' for the %dth time!",
        (char *)arg, j);
    j++;
    yield();
  }
}

// 初始化函数
void init_proc() {
  switch_boot_pcb();

  Log("Initializing processes...");

  // PA4.5: 加载4个进程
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
  
  // PA4.5: 前台程序和hello程序分时运行
  if (current == &pcb_boot) {
    // 首次调度，切换到前台程序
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

// 函数的具体实现（放在文件末尾是可以的，只要前面有声明）
void context_kload(PCB *pcb, void (*func)(void *), void *arg) {
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;

  pcb->cp = kcontext(kstack, func, arg);
}