#define CONTEXT_SIZE 152

.globl __am_asm_trap
__am_asm_trap:
  # 1. 在当前栈上分配空间
  addi sp, sp, -CONTEXT_SIZE

  # 2. 保存通用寄存器 (gpr[1] ~ gpr[31])
  sw ra, 1*4(sp)
  sw sp, 2*4(sp)  # 保存栈指针的值
  sw gp, 3*4(sp)
  sw tp, 4*4(sp)
  sw t0, 5*4(sp)
  sw t1, 6*4(sp)
  sw t2, 7*4(sp)
  sw s0, 8*4(sp)
  sw s1, 9*4(sp)
  sw a0, 10*4(sp)
  sw a1, 11*4(sp)
  sw a2, 12*4(sp)
  sw a3, 13*4(sp)
  sw a4, 14*4(sp)
  sw a5, 15*4(sp)
  sw a6, 16*4(sp)
  sw a7, 17*4(sp)
  sw s2, 18*4(sp)
  sw s3, 19*4(sp)
  sw s4, 20*4(sp)
  sw s5, 21*4(sp)
  sw s6, 22*4(sp)
  sw s7, 23*4(sp)
  sw s8, 24*4(sp)
  sw s9, 25*4(sp)
  sw s10, 26*4(sp)
  sw s11, 27*4(sp)
  sw t3, 28*4(sp)
  sw t4, 29*4(sp)
  sw t5, 30*4(sp)
  sw t6, 31*4(sp)

  # 3. 保存 CSR
  csrr t0, mcause
  csrr t1, mstatus
  csrr t2, mepc

  sw t0, 32*4(sp) # mcause
  sw t1, 33*4(sp) # mstatus
  sw t2, 34*4(sp) # mepc

  # 4. 保存 pdir (从 satp 寄存器获取当前页目录)
  csrr t0, satp
  slli t0, t0, 12  # satp.PPN << 12 = 页目录物理地址
  sw t0, 37*4(sp) # pdir
  
  # 填充其他占位符
  sw x0, 35*4(sp) # mscratch
  sw x0, 36*4(sp) # np

  # 5. 调用 C 语言处理函数
  mv a0, sp       # 参数1：当前的 Context 指针
  jal __am_irq_handle

  # 6. 恢复栈指针 (a0 是 handle 返回的新 Context 指针)
  mv sp, a0

  # 7. 恢复 CSR
  lw t1, 33*4(sp) # mstatus
  lw t2, 34*4(sp) # mepc
  
  # 调试：打印mstatus的值
  # 注意：这里不能使用printf，因为会破坏寄存器
  # 我们只能在C代码中添加调试
  
  csrw mstatus, t1
  csrw mepc, t2

  # 8. 恢复通用寄存器
  lw ra, 1*4(sp)
  # lw sp, 2*4(sp) # 注意：千万不要在这里恢复 sp
  lw gp, 3*4(sp)
  lw tp, 4*4(sp)
  lw t0, 5*4(sp)
  lw t1, 6*4(sp)
  lw t2, 7*4(sp)
  lw s0, 8*4(sp)
  lw s1, 9*4(sp)
  lw a0, 10*4(sp)
  lw a1, 11*4(sp)
  lw a2, 12*4(sp)
  lw a3, 13*4(sp)
  lw a4, 14*4(sp)
  lw a5, 15*4(sp)
  lw a6, 16*4(sp)
  lw a7, 17*4(sp)
  lw s2, 18*4(sp)
  lw s3, 19*4(sp)
  lw s4, 20*4(sp)
  lw s5, 21*4(sp)
  lw s6, 22*4(sp)
  lw s7, 23*4(sp)
  lw s8, 24*4(sp)
  lw s9, 25*4(sp)
  lw s10, 26*4(sp)
  lw s11, 27*4(sp)
  lw t3, 28*4(sp)
  lw t4, 29*4(sp)
  lw t5, 30*4(sp)
  lw t6, 31*4(sp)

  # 9. 释放栈空间并返回
  addi sp, sp, CONTEXT_SIZE
  mret
