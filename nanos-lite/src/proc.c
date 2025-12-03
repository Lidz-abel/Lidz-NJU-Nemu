#include <proc.h>

#define MAX_NR_PROC 4
extern void naive_uload(PCB *pcb, const char *filename);
extern void context_kload(PCB *pcb, void (*func)(void *), void *arg);
extern void context_uload(PCB *pcb, char *filename, char *argv[], char *envp[]);

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;
int fg_pcb = 2;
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
  // naive_uload(NULL, "/bin/timer-test");
  //  load program here
  // naive_uload(NULL, "/bin/bmp-test");
  // naive_uload(NULL, "/bin/menu");
  // naive_uload(NULL, "/bin/bird");
  naive_uload(NULL, "/bin/pal");
  //  naive_uload(NULL, "/bin/nterm");
}
// 2025-12-03 22:11:26
Context *schedule(Context *prev) {
  // printf("ready to schedule\n");
  /*
    current->cp = prev;
    current = (current == &pcb[0]) ? &pcb[fg_pcb] : &pcb[0];
    // current = &pcb[0];
    return current->cp;
    */
  return prev;
}
