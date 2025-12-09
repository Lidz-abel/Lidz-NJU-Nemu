#include "syscall.h"
#include <common.h>
#include <fs.h>
#include <memory.h>
#include <proc.h>
#include <sys/time.h>

extern void naive_uload(PCB *pcb, const char *filename);

void do_syscall(Context *c) {
  uintptr_t arg[4];
  arg[0] = c->GPR1;
  arg[1] = c->GPR2;
  arg[2] = c->GPR3;
  arg[3] = c->GPR4;

  // Log("Syscall ID=%d", arg[0]);

  switch (arg[0]) {
  case SYS_exit:
    Log("SYS_exit with code %d", arg[1]);
    naive_uload(NULL, "/bin/nterm");
    break;
  case SYS_yield:
    yield();
    c->GPRx = 0;
    break;
  case SYS_open:
    c->GPRx = fs_open((const char *)arg[1], arg[2], arg[3]);
    Log("SYS_open(\"%s\") = %d", (const char *)arg[1], c->GPRx);
    break;
  case SYS_read:
    c->GPRx = fs_read(arg[1], (void *)arg[2], arg[3]);
    break;
  case SYS_write:
    c->GPRx = fs_write(arg[1], (const void *)arg[2], arg[3]);
    break;
  case SYS_close:
    c->GPRx = fs_close(arg[1]);
    Log("SYS_close(%d) = %d", arg[1], c->GPRx);
    break;
  case SYS_lseek:
    c->GPRx = fs_lseek(arg[1], arg[2], arg[3]);
    break;
  case SYS_brk:
    // Log("SYS_brk(%p)", arg[1]);
    c->GPRx = mm_brk(arg[1]);
    // Log("SYS_brk returned %d", c->GPRx);
    break;
  case SYS_fstat:
    Log("SYS_fstat called");
    c->GPRx = 0; // success
    break;
  case SYS_gettimeofday:
    struct timeval *tv = (struct timeval *)arg[1];
    // struct timezone *tz = (struct timezone *)arg[2]; // not used
    uint64_t us = io_read(AM_TIMER_UPTIME).us;
    tv->tv_sec = us / 1000000;
    tv->tv_usec = us % 1000000;
    c->GPRx = 0;
    break;
  case SYS_execve:
    Log("SYS_execve(\"%s\")", (const char *)arg[1]);
    naive_uload(NULL, (const char *)arg[1]);
    break;
  default:
    panic("Unhandled syscall ID = %d", arg[0]);
  }
}
