#include "syscall.h"
#include <common.h>
#include <fs.h>
#include <proc.h>
#include <sys/time.h>
void do_syscall(Context *c) {
  uintptr_t arg[4];
  arg[0] = c->GPR1;

  switch (arg[0]) {
  case SYS_exit:
  case SYS_yield:
    printf("yield occures");
    break;
  default:
    panic("Unhandled syscall ID = %d", arg[0]);
  }
}
