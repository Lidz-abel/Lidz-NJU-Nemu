#include <proc.h>

#define MAX_NR_PROC 4

// ============================================================================
// 关键点：这里必须有函数声明！必须在 init_proc 之前！
// ============================================================================
extern void naive_uload(PCB *pcb, const char *filename);
extern void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]);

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

  // PA4.4 测试：单个用户进程 + 定时器中断
  char *argv[] = {NULL};
  char *envp[] = {NULL};
  context_uload(&pcb[0], "/bin/hello", argv, envp);
}

// 调度函数
Context *schedule(Context *prev) {
  // 调试：打印调度信息
  static int sched_count = 0;
  if (sched_count < 5) {
    printf("schedule #%d: current=%p, prev=%p, prev->mstatus=0x%x, MIE=%d\n", 
           ++sched_count, current, prev, prev ? prev->mstatus : 0, prev ? ((prev->mstatus >> 3) & 1) : 0);
  }
  
  // 保存当前进程的上下文
  current->cp = prev;
  
  // PA4.4 测试：如果当前是pcb_boot，切换到pcb[0]；否则保持不变
  if (current == &pcb_boot) {
    current = &pcb[0];
  }
  
  // 返回当前进程的上下文
  if (sched_count <= 5) {
    printf("schedule #%d: returning current=%p, cp=%p, cp->mstatus=0x%x, MIE=%d\n", 
           sched_count, current, current->cp, current->cp ? current->cp->mstatus : 0, 
           current->cp ? ((current->cp->mstatus >> 3) & 1) : 0);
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