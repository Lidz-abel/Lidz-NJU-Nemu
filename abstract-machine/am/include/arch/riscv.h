#ifndef ARCH_H__
#define ARCH_H__

struct Context {
  // 1. 通用寄存器 (0 - 31) -> 偏移量 0 ~ 124
  uintptr_t gpr[32]; 

  // 2. CSR 寄存器 -> 偏移量 128 ~ 136
  uintptr_t mcause;
  uintptr_t mstatus;
  uintptr_t mepc;

  // 3. 预留给 PA4.2+ 的字段 -> 偏移量 140 ~ 144
  uintptr_t mscratch;
  uintptr_t np;

  // 4. 地址空间指针 -> 偏移量 148
  void *pdir;
};

// 检查断言：确保结构体大小符合预期 (38个int * 4字节 = 152)
// #define CONTEXT_SIZE 152 

#define GPR1 gpr[17] // a7 for syscall argument
#define GPR2 gpr[10] // a0
#define GPR3 gpr[11] // a1
#define GPR4 gpr[12] // a2
#define GPRx gpr[10] // return value

#endif