#include <am.h>
#include <riscv/riscv.h>
#include <klib.h>

static Context* (*user_handler)(Event, Context*) = NULL;

extern void __am_asm_trap(void);
extern void __am_switch(Context *c);

Context* __am_irq_handle(Context *c) {
  if (user_handler) {
    Event ev = {0};
    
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

      default: 
        ev.event = EVENT_ERROR; 
        break;
    }

    // 调用 Nanos-lite 注册的回调函数
    c = user_handler(ev, c);
    assert(c != NULL);
  }

  // 在返回前切换地址空间
  __am_switch(c);

  return c;
}

bool cte_init(Context*(*handler)(Event, Context*)) {
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));
  user_handler = handler;
  return true;
}

void yield() {
  asm volatile("li a7, -1; ecall");
}

bool ienabled() { return false; }
void iset(bool enable) {}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  Context *ctx = (Context *)(kstack.end - sizeof(Context));
  // 清零整个上下文结构
  memset(ctx, 0, sizeof(Context));
  ctx->mepc = (uintptr_t)entry;
  ctx->gpr[10] = (uintptr_t)arg;
  ctx->mstatus = 0x1800;
  // 设置 mcause 为 ecall (11)，这样第一次调度时不会触发 EVENT_ERROR
  ctx->mcause = 11;
  // 内核线程不需要地址空间切换
  ctx->pdir = NULL;
  return ctx;
}