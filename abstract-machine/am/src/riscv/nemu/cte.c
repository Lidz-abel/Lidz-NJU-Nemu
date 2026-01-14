#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

// Global kernel stack pointer
// ksp == 0 means we are in kernel mode
// ksp != 0 means we are in user mode, and ksp points to kernel stack
static uintptr_t ksp = 0;

extern void __am_asm_trap(void);
extern void __am_switch(Context *c);

Context* __am_irq_handle(Context *c) {
  if (user_handler) {
    Event ev = {0};
    
    // 调试：检查中断状态
    static int irq_count = 0;
    if (irq_count < 5) {
      printf("__am_irq_handle #%d: mcause=0x%x, mstatus=0x%x, MIE=%d, MPIE=%d\n", 
             ++irq_count, c->mcause, c->mstatus, (c->mstatus >> 3) & 1, (c->mstatus >> 7) & 1);
    }
    
    // RISC-V 异常号检查
    switch (c->mcause) {
      case 11: // 0x0b: Environment call from M-mode
        // 检查系统调用号 (存放在 a7 寄存器，即 gpr[17])
        if (c->gpr[17] == -1) {
          ev.event = EVENT_YIELD;
        } else {
          ev.event = EVENT_SYSCALL;
        }
        
        // 【关键修改】
        // 既然你的 NEMU 硬件实现已经让 mepc 指向了下一条指令
        // 这里就 ❌ 不要 ❌ 再执行 c->mepc += 4 了
        // 否则会跳过 user 程序中的一条指令
        break;

      case 0x80000007: // Timer interrupt (RISC-V machine timer interrupt)
        ev.event = EVENT_IRQ_TIMER;
        break;

      default: 
        ev.event = EVENT_ERROR; 
        break;
    }

    // 调用 Nanos-lite 注册的回调函数
    c = user_handler(ev, c);
    assert(c != NULL);
    
    // 调试：检查返回的上下文
    if (irq_count <= 5) {
      printf("__am_irq_handle returning: mstatus=0x%x, MIE=%d, MPIE=%d\n", 
             c->mstatus, (c->mstatus >> 3) & 1, (c->mstatus >> 7) & 1);
    }
  }

  // 在返回前切换地址空间
  __am_switch(c);

  return c;
}

bool cte_init(Context*(*handler)(Event, Context*)) {
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));
  user_handler = handler;
  // Initialize ksp to 0 (we start in kernel mode)
  ksp = 0;
  // Initialize mscratch to 0 (kernel mode)
  asm volatile("csrw mscratch, zero");
  return true;
}

void yield() {
  asm volatile("li a7, -1; ecall");
}

bool ienabled() {
  // Read mstatus register and check MIE bit (bit 3)
  uint32_t mstatus;
  asm volatile("csrr %0, mstatus" : "=r"(mstatus));
  return (mstatus & 0x8) != 0;  // Check bit 3 (MIE)
}

void iset(bool enable) {
  // Set or clear MIE bit in mstatus
  if (enable) {
    // Set MIE bit (bit 3)
    asm volatile("csrsi mstatus, 0x8");
  } else {
    // Clear MIE bit (bit 3)
    asm volatile("csrci mstatus, 0x8");
  }
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  Context *ctx = (Context *)(kstack.end - sizeof(Context));
  // 清零整个上下文结构
  memset(ctx, 0, sizeof(Context));
  ctx->mepc = (uintptr_t)entry;
  ctx->gpr[10] = (uintptr_t)arg;
  ctx->mstatus = 0x1800;  // MPP=M-mode, MIE=0
  // 设置 mcause 为 ecall (11)，这样第一次调度时不会触发 EVENT_ERROR
  ctx->mcause = 11;
  // 内核线程不需要地址空间切换
  ctx->pdir = NULL;
  // 内核线程的 np 为 0 (KERNEL)
  ctx->np = 0;
  return ctx;
}