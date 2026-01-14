#define CONTEXT_SIZE 152

.globl __am_asm_trap
__am_asm_trap:
  # ========== Stack Switching using mscratch ==========
  # Before: mscratch = ksp (if user mode) or 0 (if kernel mode)
  #         sp = user sp (if user mode) or kernel sp (if kernel mode)
  
  # (1) Atomically exchange sp and mscratch
  csrrw sp, mscratch, sp
  # After:  sp = old mscratch (ksp or 0)
  #         mscratch = old sp (user sp or kernel sp)
  
  # (2) Check if we came from user mode or kernel mode
  bnez sp, from_user_mode
  
from_kernel_mode:
  # sp == 0, so we came from kernel mode
  # mscratch now contains the kernel sp
  # Restore sp from mscratch
  csrr sp, mscratch
  # Now sp = kernel sp, mscratch = kernel sp
  j allocate_context

from_user_mode:
  # sp != 0, so we came from user mode
  # sp now = ksp (kernel stack pointer)
  # mscratch now = user sp
  # We're good to go, sp already points to kernel stack

allocate_context:
  # ========== Allocate space for Context on stack ==========
  addi sp, sp, -CONTEXT_SIZE

  # ========== Save general purpose registers ==========
  sw x1, 1*4(sp)   # ra
  # x2 (sp) will be saved later from mscratch
  sw x3, 3*4(sp)   # gp
  sw x4, 4*4(sp)   # tp
  sw x5, 5*4(sp)   # t0
  sw x6, 6*4(sp)   # t1
  sw x7, 7*4(sp)   # t2
  sw x8, 8*4(sp)   # s0/fp
  sw x9, 9*4(sp)   # s1
  sw x10, 10*4(sp) # a0
  sw x11, 11*4(sp) # a1
  sw x12, 12*4(sp) # a2
  sw x13, 13*4(sp) # a3
  sw x14, 14*4(sp) # a4
  sw x15, 15*4(sp) # a5
  sw x16, 16*4(sp) # a6
  sw x17, 17*4(sp) # a7
  sw x18, 18*4(sp) # s2
  sw x19, 19*4(sp) # s3
  sw x20, 20*4(sp) # s4
  sw x21, 21*4(sp) # s5
  sw x22, 22*4(sp) # s6
  sw x23, 23*4(sp) # s7
  sw x24, 24*4(sp) # s8
  sw x25, 25*4(sp) # s9
  sw x26, 26*4(sp) # s10
  sw x27, 27*4(sp) # s11
  sw x28, 28*4(sp) # t3
  sw x29, 29*4(sp) # t4
  sw x30, 30*4(sp) # t5
  sw x31, 31*4(sp) # t6

  # ========== Save CSR registers and original sp ==========
  csrr t0, mcause
  csrr t1, mstatus
  csrr t2, mepc
  csrr t3, mscratch  # Get the original sp (user or kernel)

  sw t0, 32*4(sp)  # mcause
  sw t1, 33*4(sp)  # mstatus
  sw t2, 34*4(sp)  # mepc
  sw t3, 2*4(sp)   # Save original sp to gpr[2]

  # ========== Determine privilege level and set np ==========
  # We need to check if we came from user or kernel mode
  # We can check if the original mscratch (before csrrw) was 0 or not
  # But we've already lost that information...
  # Let's use a different approach: check if t3 (original sp) is in user range
  
  # For now, let's use a simpler approach:
  # If original sp (t3) >= 0x80000000, it's kernel sp
  # If original sp (t3) < 0x80000000, it's user sp
  li t4, 0x80000000
  bgeu t3, t4, set_np_kernel
  
set_np_user:
  # We came from user mode, set np = 1
  li t0, 1
  sw t0, 36*4(sp)  # np = 1 (USER)
  # Set mscratch to 0 to indicate we're now in kernel mode
  csrw mscratch, zero
  j call_handler

set_np_kernel:
  # We came from kernel mode, set np = 0
  sw zero, 36*4(sp)  # np = 0 (KERNEL)
  # Set mscratch to 0
  csrw mscratch, zero

call_handler:
  # ========== Call C handler ==========
  mv a0, sp  # Pass Context pointer as argument
  jal __am_irq_handle

  # ========== Restore from returned Context ==========
  mv sp, a0  # sp now points to the (possibly different) Context

  # ========== Check np to determine if we're returning to user or kernel ==========
  lw t0, 36*4(sp)  # Load np
  beqz t0, restore_to_kernel

restore_to_user:
  # Returning to user mode
  # Save kernel sp to mscratch (sp + CONTEXT_SIZE)
  addi t1, sp, CONTEXT_SIZE
  csrw mscratch, t1
  j restore_context

restore_to_kernel:
  # Returning to kernel mode
  # Set mscratch to 0
  csrw mscratch, zero

restore_context:
  # ========== Restore CSR registers ==========
  lw t1, 33*4(sp)  # mstatus
  lw t2, 34*4(sp)  # mepc
  csrw mstatus, t1
  csrw mepc, t2

  # ========== Restore general purpose registers ==========
  lw x1, 1*4(sp)   # ra
  # x2 (sp) will be restored last
  lw x3, 3*4(sp)   # gp
  lw x4, 4*4(sp)   # tp
  lw x5, 5*4(sp)   # t0
  lw x6, 6*4(sp)   # t1
  lw x7, 7*4(sp)   # t2
  lw x8, 8*4(sp)   # s0/fp
  lw x9, 9*4(sp)   # s1
  lw x10, 10*4(sp) # a0
  lw x11, 11*4(sp) # a1
  lw x12, 12*4(sp) # a2
  lw x13, 13*4(sp) # a3
  lw x14, 14*4(sp) # a4
  lw x15, 15*4(sp) # a5
  lw x16, 16*4(sp) # a6
  lw x17, 17*4(sp) # a7
  lw x18, 18*4(sp) # s2
  lw x19, 19*4(sp) # s3
  lw x20, 20*4(sp) # s4
  lw x21, 21*4(sp) # s5
  lw x22, 22*4(sp) # s6
  lw x23, 23*4(sp) # s7
  lw x24, 24*4(sp) # s8
  lw x25, 25*4(sp) # s9
  lw x26, 26*4(sp) # s10
  lw x27, 27*4(sp) # s11
  lw x28, 28*4(sp) # t3
  lw x29, 29*4(sp) # t4
  lw x30, 30*4(sp) # t5
  lw x31, 31*4(sp) # t6

  # ========== Restore sp and return ==========
  lw x2, 2*4(sp)   # Restore sp from context
  mret
