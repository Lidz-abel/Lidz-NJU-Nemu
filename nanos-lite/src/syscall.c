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

  Log("syscall: %d", arg[0]);

  switch (arg[0]) {
  case SYS_exit:
    halt(arg[1]);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  case SYS_write: {
    int fd = arg[1];
    void *buf = (void *)arg[2];
    size_t len = arg[3];
    // Only support stdout (1) and stderr (2) for now
    if (fd == 1 || fd == 2) {
      for (size_t i = 0; i < len; i++) {
        putch(((char *)buf)[i]);
      }
      c->GPRx = len;
    } else {
      c->GPRx = -1;
    }
    break;
  }
  case SYS_brk:
    // Temporarily return 0 to indicate we don't support dynamic memory
    // allocation
    c->GPRx = 0;
    break;
  default:
    panic("Unhandled syscall ID = %d", arg[0]);
  }
}
