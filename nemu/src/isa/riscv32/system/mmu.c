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
#include <memory/vaddr.h>
#include <memory/paddr.h>

int isa_mmu_check(vaddr_t vaddr, int len, int type) {
  // Check if Sv32 paging is enabled (satp.MODE == 1)
  if (cpu.satp.sig.MODE == Sv32) {
    return MMU_TRANSLATE;
  }
  return MMU_DIRECT;
}

paddr_t isa_mmu_translate(vaddr_t vaddr, int len, int type) {
  // Sv32 two-level page table walk
  
  // Get page directory base address from satp.PPN
  paddr_t pgdir_base = cpu.satp.sig.PPN << 12;
  
  // Extract VPN[1] (bits 31-22) and VPN[0] (bits 21-12)
  uint32_t vpn1 = (vaddr >> 22) & 0x3FF;
  uint32_t vpn0 = (vaddr >> 12) & 0x3FF;
  uint32_t offset = vaddr & 0xFFF;
  
  // Read page directory entry (PDE)
  paddr_t pde_addr = pgdir_base + vpn1 * 4;
  uint32_t pde = paddr_read(pde_addr, 4);
  
  // Check valid bit (bit 0)
  if ((pde & 1) == 0) {
    const char *type_str = (type == MEM_TYPE_IFETCH) ? "IFETCH" : 
                           (type == MEM_TYPE_READ) ? "READ" : "WRITE";
    printf("PDE not valid: vaddr=0x%08x, type=%s, vpn1=%d, pde_addr=0x%08x, pde=0x%08x, pgdir_base=0x%08x, PC=0x%08x\n", 
        vaddr, type_str, vpn1, pde_addr, pde, pgdir_base, cpu.pc);
    fflush(stdout);
    assert(0);
  }
  
  // Get page table base address from PDE.PPN (bits 31-10)
  paddr_t pgtab_base = (pde >> 10) << 12;
  
  // Read page table entry (PTE)
  paddr_t pte_addr = pgtab_base + vpn0 * 4;
  uint32_t pte = paddr_read(pte_addr, 4);
  
  // Check valid bit (bit 0)
  if ((pte & 1) == 0) {
    const char *type_str = (type == MEM_TYPE_IFETCH) ? "IFETCH" : 
                           (type == MEM_TYPE_READ) ? "READ" : "WRITE";
    printf("PTE not valid: vaddr=0x%08x, type=%s, vpn0=%d, pte_addr=0x%08x, pte=0x%08x, PC=0x%08x\n", 
        vaddr, type_str, vpn0, pte_addr, pte, cpu.pc);
    fflush(stdout);
    assert(0);
  }
  
  // Get physical page number from PTE.PPN (bits 31-10)
  paddr_t ppn = (pte >> 10) << 12;
  
  // Construct physical address
  paddr_t paddr = ppn | offset;
  
  // For kernel addresses (>= 0x80000000), verify identical mapping
  if (vaddr >= 0x80000000) {
    if (paddr != vaddr) {
      printf("Kernel mapping error: vaddr=0x%08x, paddr=0x%08x, PC=0x%08x\n", vaddr, paddr, cpu.pc);
      fflush(stdout);
      assert(0);
    }
  }
  
  return paddr;
}
