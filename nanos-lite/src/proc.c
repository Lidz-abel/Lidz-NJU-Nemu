#include <proc.h>

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite with arg '%p' for the %dth time!",
        (uintptr_t)arg, j);
    j++;
    yield();
  }
}

void init_proc() {
  switch_boot_pcb();

  Log("Initializing processes...");

  // load program here
  pcb[0].cp = kcontext((Area){pcb[0].stack, pcb[0].stack + STACK_SIZE},
                       hello_fun, NULL);
}

Context *schedule(Context *prev) {
  current->cp = prev;
  current = (current == &pcb[0]) ? &pcb_boot : &pcb[0];
  return current->cp;
}
