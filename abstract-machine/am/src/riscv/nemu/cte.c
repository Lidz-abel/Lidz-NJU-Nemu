#include <am.h>
#include <klib.h>
#include <riscv/riscv.h>

static Context *(*user_handler)(Event, Context *) = NULL;
extern void __am_get_cur_as(Context *c);
extern void __am_switch(Context *c);

#define SYSCALL_EVENT ((c->mcause >= 0) && (c->mcause < 20))

Context *__am_irq_handle(Context *c) {
  if (user_handler) {
    Event ev = {0};
    if (c->mcause == -1) {
      ev.event = EVENT_YIELD;
    } else if (c->mcause == 0x80000007) {
      ev.event = EVENT_IRQ_TIMER;
    } else if (SYSCALL_EVENT) {
      if (c->GPR1 == -1) {
        ev.event = EVENT_YIELD;
      } else {
        ev.event = EVENT_SYSCALL;
      }
    } else {
      ev.event = EVENT_ERROR;
    }

    c = user_handler(ev, c);
    assert(c != NULL);
  }
  __am_switch(c);
  return c;
}

extern void __am_asm_trap(void);

bool cte_init(Context *(*handler)(Event, Context *)) {
  // initialize exception entry
  asm volatile("csrw mtvec, %0" : : "r"(__am_asm_trap));

  // register event handler
  user_handler = handler;

  return true;
}

Context *kcontext(Area kstack, void (*entry)(void *), void *arg) {
  return NULL;
}

void yield() {
#ifdef __riscv_e
  asm volatile("li a5, -1; ecall");
#else
  asm volatile("li a7, -1; ecall");
#endif
}

bool ienabled() { return false; }

void iset(bool enable) {}
