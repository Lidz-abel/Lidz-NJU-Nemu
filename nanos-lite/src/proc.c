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

  // 测试内核线程上下文切换
  // context_kload(&pcb[0], hello_fun, "A");
  
  // 测试用户进程加载 (可以选择以下任一配置进行测试)
  
  // 配置1: 两个内核线程
  // context_kload(&pcb[1], hello_fun, "B");
  
  // 测试 6: 单个用户进程完整测试
  char *hello_argv[] = {"/bin/hello", NULL};
  char *hello_envp[] = {NULL};
  context_uload(&pcb[0], "/bin/hello", hello_argv, hello_envp);
  
  // 暂时不运行内核线程，只运行用户进程
  // context_kload(&pcb[1], hello_fun, "B");
  
  // 配置3: 一个内核线程 + 一个用户进程 (取消注释以测试)
  // context_kload(&pcb[0], hello_fun, "A");
  // char *argv[] = {NULL};
  // char *envp[] = {NULL};
  // context_uload(&pcb[1], "/bin/hello", argv, envp);
  
  // 配置4: 测试 PAL 带 --skip 参数 (取消注释以测试)
  // char *pal_argv[] = {"/bin/pal", "--skip", NULL};
  // char *pal_envp[] = {NULL};
  // context_uload(&pcb[0], "/bin/pal", pal_argv, pal_envp);
  // context_kload(&pcb[1], hello_fun, "B");
  
  // 配置5: 测试 SYS_execve (exec-test)
  // char *exec_argv[] = {"/bin/exec-test", NULL};
  // char *exec_envp[] = {NULL};
  // context_uload(&pcb[0], "/bin/exec-test", exec_argv, exec_envp);
  // context_kload(&pcb[1], hello_fun, "B");
  
  // 配置6: 直接启动 nterm (取消注释以测试)
  // naive_uload(NULL, "/bin/nterm");
}

// 调度函数
Context *schedule(Context *prev) {
  current->cp = prev;
  Log("schedule: saving prev context to current PCB");
  Log("  current=%p, current->cp=%p", current, current->cp);
  if (prev) {
    Log("  prev->pdir=%p, prev->mepc=0x%x", prev->pdir, (unsigned int)prev->mepc);
  }
  
  // 简单调度：只运行pcb[0]
  current = &pcb[0];
  Log("schedule: switching to pcb[0]");
  Log("  pcb[0].cp=%p", pcb[0].cp);
  if (pcb[0].cp) {
    Log("  pcb[0].cp->pdir=%p, pcb[0].cp->mepc=0x%x", 
        pcb[0].cp->pdir, (unsigned int)pcb[0].cp->mepc);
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