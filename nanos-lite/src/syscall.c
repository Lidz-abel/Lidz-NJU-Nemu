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
    Log("SYS_exit called with %d", arg[1]);
    halt(arg[1]);
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  case SYS_open:
    c->GPRx = fs_open((const char *)arg[1], arg[2], arg[3]);
    Log("SYS_open called with %s, returning %d", (char *)arg[1], c->GPRx);
    break;
  case SYS_read:
    c->GPRx = fs_read(arg[1], (void *)arg[2], arg[3]);
    Log("SYS_read called with fd %d, len %d, returning %d", arg[1], arg[3],
        c->GPRx);
    break;
  case SYS_write:
    c->GPRx = fs_write(arg[1], (const void *)arg[2], arg[3]);
    Log("SYS_write called with fd %d, len %d, returning %d", arg[1], arg[3],
        c->GPRx);
    break;
  case SYS_close:
    c->GPRx = fs_close(arg[1]);
    Log("SYS_close called with fd %d, returning %d", arg[1], c->GPRx);
    break;
  case SYS_lseek:
    c->GPRx = fs_lseek(arg[1], arg[2], arg[3]);
    Log("SYS_lseek called with fd %d, offset %d, whence %d, returning %d",
        arg[1], arg[2], arg[3], c->GPRx);
    break;
  case SYS_brk:
    c->GPRx = 0;
    break;
  default:
    panic("Unhandled syscall ID = %d", arg[0]);
  }
}
