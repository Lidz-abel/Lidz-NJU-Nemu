#include <proc.h>

#define MAX_NR_PROC 4

// ============================================================================
// 关键点：这里必须有函数声明！必须在 init_proc 之前！
// ============================================================================
extern void naive_uload(PCB *pcb, const char *filename);
extern void context_uload(PCB *pcb, char *filename, char *argv[], char *envp[]);

//这就是你缺失的那一行声明：
void context_kload(PCB *pcb, void (*func)(void *), void *arg); 

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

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

  // 因为上面第12行已经声明了 context_kload，这里调用就安全了
  context_kload(&pcb[0], hello_fun, "A");
  context_kload(&pcb[1], hello_fun, "B");

  // naive_uload(NULL, "/bin/nterm");
}

// 调度函数
Context *schedule(Context *prev) {
  current->cp = prev;
  current = (current == &pcb[0] ? &pcb[1] : &pcb[0]);
  return current->cp;
}

// 函数的具体实现（放在文件末尾是可以的，只要前面有声明）
void context_kload(PCB *pcb, void (*func)(void *), void *arg) {
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;

  pcb->cp = kcontext(kstack, func, arg);
}