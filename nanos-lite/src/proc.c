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
  // ========== 修改开始 ==========
  // pcb[0]: 仙剑奇侠传 (前台程序1) - 按F1切换
  // pcb[1]: Flappy Bird (前台程序2) - 按F2切换
  // pcb[2]: NSlider (前台程序3) - 按F3切换
  // pcb[3]: hello (后台程序)
  // ========== 修改结束 ==========
  char *argv[] = {NULL};
  char *envp[] = {NULL};
  
  // ========== 修改开始 ==========
  // 临时测试：先用NTerm验证调度逻辑是否正确
  context_uload(&pcb[0], "/bin/nterm", argv, envp);  // 临时改回NTerm测试
  // context_uload(&pcb[0], "/bin/pal", argv, envp);     // PAL有问题，暂时注释
  // ========== 修改结束 ==========
  context_uload(&pcb[1], "/bin/bird", argv, envp);
  context_uload(&pcb[2], "/bin/nslider", argv, envp);
  context_uload(&pcb[3], "/bin/hello", argv, envp);
  
  // ========== 修改开始 ==========
  // 默认前台程序是仙剑奇侠传
  // ========== 修改结束 ==========
  fg_pcb = &pcb[0];
  
  // ========== 修改开始 ==========
  Log("Loaded 4 processes: NTerm(test), Bird, NSlider, hello");
  Log("Default foreground: NTerm (press F1/F2/F3 to switch)");
  // ========== 修改结束 ==========
}

// 调度函数
// ========== 修改开始 ==========
// 修复说明：原来的调度逻辑使用指针比较 (current == fg_pcb)
// 当fg_pcb通过F1/F2/F3改变后，这个比较会失败
// 改用进程索引比较，更加可靠
// ========== 修改结束 ==========
Context *schedule(Context *prev) {
  // 保存当前进程的上下文
  current->cp = prev;

  // ========== 修改开始 ==========
  // 计算当前进程的索引
  int current_idx = -1;
  if (current == &pcb_boot) {
    current_idx = -1;  // boot进程
  } else {
    current_idx = current - &pcb[0];  // 计算pcb数组索引
  }
  
  // 计算前台进程的索引
  int fg_idx = fg_pcb - &pcb[0];
  
  // 调度逻辑：在前台程序和后台hello程序之间轮转
  if (current_idx == -1) {
    // 从boot进程切换到前台程序
    current = fg_pcb;
  } else if (current_idx == fg_idx) {
    // 当前是前台程序，切换到后台hello程序
    current = &pcb[3];
  } else {
    // 当前是后台程序，切换回前台程序
    current = fg_pcb;
  }
  
  // 添加调试日志
  Log("[schedule] prev_idx=%d, fg_idx=%d, next_idx=%d", 
      current_idx, fg_idx, (int)(current - &pcb[0]));
  // ========== 修改结束 ==========
  
  return current->cp;
}

void context_kload(PCB *pcb, void (*func)(void *), void *arg) {
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;

  pcb->cp = kcontext(kstack, func, arg);
}