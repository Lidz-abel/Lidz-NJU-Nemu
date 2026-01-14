/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>

word_t isa_raise_intr(word_t NO, vaddr_t epc) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * Then return the address of the interrupt/exception vector.
   */
  cpu.mepc = epc;
  cpu.mcause.val=NO;
  cpu.mstatus.sig.MPIE=cpu.mstatus.sig.MIE;
  cpu.mstatus.sig.MIE=0;
  return cpu.mtvec.val;
}

word_t isa_query_intr() {
  // 调试：检查中断状态
  static int check_count = 0;
  if (check_count < 20 && cpu.INTR) {
    printf("isa_query_intr: INTR=%d, MIE=%d, check_count=%d\n", 
           cpu.INTR, cpu.mstatus.sig.MIE, ++check_count);
  }
  
  if(cpu.INTR&&cpu.mstatus.sig.MIE){
    cpu.INTR=0;
    return INTR_TIMER;
  }
  return INTR_EMPTY;
}
