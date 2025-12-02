#include "syscall.h"
#include <common.h>
#include <fs.h>
#include <proc.h>
#include <sys/time.h>
void do_syscall(Context *c) {
  uintptr_t arg[4];
  arg[0] = c->GPR1;
  arg[1] = c->GPR2;
  arg[2] = c->GPR3;
  arg[3] = c->GPR4;

  switch (arg[0]) {
  case SYS_exit:
    halt(arg[1]);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  default:
    panic("Unhandled syscall ID = %d", arg[0]);
  }
}
