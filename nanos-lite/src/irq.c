
#include <common.h>
extern Context *schedule(Context *prev);
extern void do_syscall(Context *c);

static Context *do_event(Event e, Context *c) {
  Log("do_event: event=%d, c=%p, c->pdir=%p, c->mepc=0x%x", 
      e.event, c, c ? c->pdir : NULL, c ? (unsigned int)c->mepc : 0);
  
  switch (e.event) {
  case EVENT_YIELD:
    printf("yield occures\n");
    c = schedule(c);
    break;
  case EVENT_SYSCALL:
    do_syscall(c);
    break;
  case EVENT_IRQ_TIMER:
    // Timer interrupt occurred, perform context switch
    printf("Timer interrupt\n");
    c = schedule(c);
    break;
  default:
    panic("Unhandled event ID = %d", e.event);
  }

  Log("do_event: returning c=%p, c->pdir=%p, c->mepc=0x%x", 
      c, c ? c->pdir : NULL, c ? (unsigned int)c->mepc : 0);
  return c;
}

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
