#include <elf.h>
#include <fs.h>
#include <proc.h>

// ========== 修改开始 ==========
// 定义PTE类型（用于BSS段bug修复中的页表查找）
#ifdef HAS_VME
typedef uintptr_t PTE;
#endif
// ========== 修改结束 ==========

#ifdef __LP64__
#define Elf_Ehdr Elf64_Ehdr
#define Elf_Phdr Elf64_Phdr
#else
#define Elf_Ehdr Elf32_Ehdr
#define Elf_Phdr Elf32_Phdr
#endif

extern size_t ramdisk_read(void *buf, size_t offset, size_t len);
extern size_t ramdisk_write(const void *buf, size_t offset, size_t len);

static uintptr_t loader(PCB *pcb, const char *filename) {
  /*
  Elf_Ehdr ELFheader;
  Elf_Phdr PROheader;
  memset(ELFheader.e_ident, 0xff, 4);

  int fd = fs_open(filename, 0, 0);
  size_t base = file_load(fd);
  // read ELF header:
  ramdisk_read((void *)(&ELFheader), base, sizeof(Elf_Ehdr));
  // Judge:
  assert(*(uint32_t*)(ELFheader.e_ident) == 0x464c457f);

  uintptr_t ret_addr = ELFheader.e_entry;
  size_t pro_off = ELFheader.e_phoff;
  size_t pro_num = ELFheader.e_phnum;
  size_t pro_size = ELFheader.e_phentsize;
  //Log("elf header reading over");
  // read Segment headers and LOAD:
  for(int i = 0; i < pro_num; i++){

    ramdisk_read((void *)(&PROheader), base + pro_off + i * pro_size, pro_size);
    if(PROheader.p_type == PT_LOAD){
      // load by page :
      fs_lseek(fd, PROheader.p_offset, SEEK_SET);
      void *va = (void *)PROheader.p_vaddr;
      void *pa = NULL;
      size_t load_sz = 0, read_sz = 0;

      while(load_sz < PROheader.p_filesz){
        void *align_va_end = (void *)(((uintptr_t)va & (~0xfff)) + PGSIZE);
        void *align_va_begin = (void *)((uintptr_t)va & (~0xfff));
        void *va_off = (void *)((uintptr_t)va & (0xfff));
        pa = new_page(1);
        //Log("pa is %p", pa);
        read_sz = (align_va_end - va <= (PROheader.p_filesz - load_sz)) ?
                                    (align_va_end - va) : (PROheader.p_filesz -
  load_sz);
        //Log("now mapping %p to %p", align_va_begin, pa);
        map(&pcb -> as, align_va_begin, pa, 0);

        // load into mm:
        fs_read(fd, (void *)((uintptr_t)va_off + (uintptr_t)pa), read_sz);
        load_sz += read_sz;
        va = va + read_sz;

      }
      //Log("filesz part loading over");
      size_t bss_sz = PROheader.p_memsz - PROheader.p_filesz;
      load_sz = 0, read_sz = 0;
      va = (void *)PROheader.p_vaddr + PROheader.p_filesz;
      //Log("va is %p", va);
      while(load_sz < bss_sz){
        void *align_va_end = (void *)(((uintptr_t)va & (~0xfff)) + PGSIZE);
        void *align_va_begin = (void *)((uintptr_t)va & (~0xfff));
        void *va_off = (void *)((uintptr_t)va & (0xfff));
        if((uintptr_t)va_off == 0) {
          // new page alloc:
          pa = new_page(1);
          //Log("pa is %p", pa);
          //Log("now mapping %p to %p", align_va_end, pa);
          map(&pcb -> as, align_va_begin, pa, 0);
        }
        read_sz = (align_va_end - va <= bss_sz - load_sz) ?
                                    (align_va_end - va) : (bss_sz - load_sz);
        memset((void *)((uintptr_t)va_off + (uintptr_t)pa), 0, read_sz);
        load_sz += read_sz;
        va = va + read_sz;
        //Log("bss loading over");
      }
      // ramdisk_read((void *)(PROheader.p_vaddr), base + PROheader.p_offset,
  PROheader.p_filesz);
      // memset((void*)(PROheader.p_vaddr + PROheader.p_filesz), 0,
  PROheader.p_memsz - PROheader.p_filesz);
      //Log("one segment loading over");
    }
  }
  //Log("loading  over");
  return ret_addr;
  */
  Elf_Ehdr elf_hdr;
  Elf_Phdr pro_hdr;

  int fd = fs_open(filename, 0, 0);
  fs_read(fd, &elf_hdr, sizeof(Elf_Ehdr));

  assert(*(uint32_t *)elf_hdr.e_ident == 0x464c457f);

  for (int i = 0; i < elf_hdr.e_phnum; i++) {
    size_t phoff = elf_hdr.e_phoff + i * elf_hdr.e_phentsize;
    fs_lseek(fd, phoff, SEEK_SET);
    fs_read(fd, &pro_hdr, sizeof(Elf_Phdr));

    if (pro_hdr.p_type == PT_LOAD) {
      fs_lseek(fd, pro_hdr.p_offset, SEEK_SET);
      fs_read(fd, (void *)pro_hdr.p_vaddr, pro_hdr.p_filesz);

      if (pro_hdr.p_memsz > pro_hdr.p_filesz) {
        memset((void *)(pro_hdr.p_vaddr + pro_hdr.p_filesz), 0,
               pro_hdr.p_memsz - pro_hdr.p_filesz);
      }
    }
  }
  fs_close(fd);

  return elf_hdr.e_entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", entry);
  ((void (*)())entry)();
}

// 用户进程上下文加载
void context_uload(PCB *pcb, const char *filename, char *const argv[], char *const envp[]) {
#ifdef HAS_VME
  // 1. 创建地址空间
  protect(&pcb->as);
  
  // 2. 页式加载 ELF 文件
  Elf_Ehdr elf_hdr;
  Elf_Phdr pro_hdr;

  int fd = fs_open(filename, 0, 0);
  fs_read(fd, &elf_hdr, sizeof(Elf_Ehdr));
  assert(*(uint32_t *)elf_hdr.e_ident == 0x464c457f);

  // 遍历程序头，页式加载每个 LOAD 段
  for (int i = 0; i < elf_hdr.e_phnum; i++) {
    size_t phoff = elf_hdr.e_phoff + i * elf_hdr.e_phentsize;
    fs_lseek(fd, phoff, SEEK_SET);
    fs_read(fd, &pro_hdr, sizeof(Elf_Phdr));

    if (pro_hdr.p_type == PT_LOAD) {
      // 页式加载段
      fs_lseek(fd, pro_hdr.p_offset, SEEK_SET);
      
      void *va = (void *)pro_hdr.p_vaddr;
      size_t remaining = pro_hdr.p_filesz;
      
      // 加载文件内容
      while (remaining > 0) {
        // 计算当前页的虚拟地址（页对齐）
        void *page_va = (void *)((uintptr_t)va & ~(PGSIZE - 1));
        // 计算页内偏移
        size_t offset = (uintptr_t)va & (PGSIZE - 1);
        // 计算本页要读取的字节数
        size_t to_read = (PGSIZE - offset < remaining) ? (PGSIZE - offset) : remaining;
        
        // ========== 修改开始 ==========
        // 检查页是否已经被映射（避免重复映射）
        PTE *pgdir = (PTE *)pcb->as.ptr;
        uintptr_t vpn1 = ((uintptr_t)page_va >> 22) & 0x3FF;
        uintptr_t vpn0 = ((uintptr_t)page_va >> 12) & 0x3FF;
        
        void *pa;
        if ((pgdir[vpn1] & 1) == 0) {
          // 页表不存在，需要分配新页
          pa = new_page(1);
          map(&pcb->as, page_va, pa, 0);
        } else {
          // 页表存在，检查页表项
          PTE *pgtab = (PTE *)(((pgdir[vpn1] >> 10) << 12));
          if ((pgtab[vpn0] & 1) == 0) {
            // 页表项不存在，需要分配新页
            pa = new_page(1);
            map(&pcb->as, page_va, pa, 0);
          } else {
            // 页已经映射，获取物理地址
            pa = (void *)(((pgtab[vpn0] >> 10) << 12));
          }
        }
        // ========== 修改结束 ==========
        
        // 读取数据到物理页
        fs_read(fd, pa + offset, to_read);
        
        va += to_read;
        remaining -= to_read;
      }
      
      // 处理 BSS 段（memsz > filesz 的部分）
      if (pro_hdr.p_memsz > pro_hdr.p_filesz) {
        va = (void *)(pro_hdr.p_vaddr + pro_hdr.p_filesz);
        remaining = pro_hdr.p_memsz - pro_hdr.p_filesz;
        
        while (remaining > 0) {
          void *page_va = (void *)((uintptr_t)va & ~(PGSIZE - 1));
          size_t offset = (uintptr_t)va & (PGSIZE - 1);
          size_t to_zero = (PGSIZE - offset < remaining) ? (PGSIZE - offset) : remaining;
          
          void *pa;
          if (offset == 0) {
            // 新页，需要分配并映射
            pa = new_page(1);
            map(&pcb->as, page_va, pa, 0);
            // new_page(1) 已经清零了整个页，所以不需要额外清零
          } else {
            // 页已经存在（在加载 filesz 时分配）
            // 需要找到物理地址并清零剩余部分
            // 通过页表查找物理地址
            PTE *pgdir = (PTE *)pcb->as.ptr;
            uintptr_t vpn1 = ((uintptr_t)page_va >> 22) & 0x3FF;
            uintptr_t vpn0 = ((uintptr_t)page_va >> 12) & 0x3FF;
            
            // 页表应该已经存在
            assert((pgdir[vpn1] & 1) != 0);
            PTE *pgtab = (PTE *)(((pgdir[vpn1] >> 10) << 12));
            
            // 页表项应该已经存在
            assert((pgtab[vpn0] & 1) != 0);
            pa = (void *)(((pgtab[vpn0] >> 10) << 12));
            
            // 清零BSS部分
            memset(pa + offset, 0, to_zero);
          }
          
          va += to_zero;
          remaining -= to_zero;
        }
      }
    }
  }
  fs_close(fd);
  
  uintptr_t entry = elf_hdr.e_entry;
  
  // 3. 分配并映射用户栈 (32KB = 8 pages)
  // 用户栈位于虚拟地址空间末尾
  void *ustack_top = pcb->as.area.end;
  void *ustack_bottom = ustack_top - 8 * PGSIZE;
  
  // 映射用户栈的每一页，并保存物理地址
  void *ustack_pages[8];
  for (int i = 0; i < 8; i++) {
    void *va = ustack_bottom + i * PGSIZE;
    void *pa = new_page(1);
    ustack_pages[i] = pa;
    map(&pcb->as, va, pa, 0);
  }
  
  // 4. 在用户栈上设置 argc/argv/envp
  // 计算 argc
  int argc = 0;
  if (argv != NULL) {
    while (argv[argc] != NULL) argc++;
  }
  
  // 计算 envc
  int envc = 0;
  if (envp != NULL) {
    while (envp[envc] != NULL) envc++;
  }
  
  // 辅助函数：将虚拟地址转换为物理地址（仅用于用户栈）
  #define VA_TO_PA(va) ({ \
    uintptr_t _va = (uintptr_t)(va); \
    uintptr_t _offset = _va - (uintptr_t)ustack_bottom; \
    uintptr_t _page_idx = _offset / PGSIZE; \
    uintptr_t _page_off = _offset % PGSIZE; \
    (void *)((uintptr_t)ustack_pages[_page_idx] + _page_off); \
  })
  
  // 从栈顶开始放置字符串（使用虚拟地址计算，物理地址写入）
  uintptr_t str_ptr = (uintptr_t)ustack_top;
  
  // 复制 envp 字符串
  uintptr_t envp_ptrs[envc + 1];
  for (int i = envc - 1; i >= 0; i--) {
    size_t len = strlen(envp[i]) + 1;
    str_ptr -= len;
    // 通过物理地址复制字符串
    strcpy(VA_TO_PA(str_ptr), envp[i]);
    envp_ptrs[i] = str_ptr;
  }
  envp_ptrs[envc] = 0;
  
  // 复制 argv 字符串
  uintptr_t argv_ptrs[argc + 1];
  for (int i = argc - 1; i >= 0; i--) {
    size_t len = strlen(argv[i]) + 1;
    str_ptr -= len;
    // 通过物理地址复制字符串
    strcpy(VA_TO_PA(str_ptr), argv[i]);
    argv_ptrs[i] = str_ptr;
  }
  argv_ptrs[argc] = 0;
  
  // 对齐到 sizeof(uintptr_t)
  str_ptr = str_ptr & ~(sizeof(uintptr_t) - 1);
  
  // 放置 envp 指针数组
  for (int i = envc; i >= 0; i--) {
    str_ptr -= sizeof(uintptr_t);
    *(uintptr_t *)VA_TO_PA(str_ptr) = envp_ptrs[i];
  }
  
  // 放置 argv 指针数组
  for (int i = argc; i >= 0; i--) {
    str_ptr -= sizeof(uintptr_t);
    *(uintptr_t *)VA_TO_PA(str_ptr) = argv_ptrs[i];
  }
  
  // 放置 argc
  str_ptr -= sizeof(uintptr_t);
  *(uintptr_t *)VA_TO_PA(str_ptr) = argc;
  
  // 5. 创建内核栈区域
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;
  
  // 6. 创建用户进程上下文
  pcb->cp = ucontext(&pcb->as, kstack, (void *)entry);
  
  // 7. 设置 GPRx 指向 argc 的位置
  pcb->cp->GPRx = str_ptr;
  
  Log("context_uload: entry=%p, argc=%d, GPRx=%p", (void *)entry, argc, (void *)pcb->cp->GPRx);
#else
  // 原有的非分页实现
  uintptr_t entry = loader(pcb, filename);
  
  // 分配用户栈 (32KB = 8 pages)
  void *ustack = new_page(8);
  void *ustack_end = ustack + 8 * PGSIZE;
  
  // 在用户栈上设置 argc/argv/envp
  int argc = 0;
  if (argv != NULL) {
    while (argv[argc] != NULL) argc++;
  }
  
  int envc = 0;
  if (envp != NULL) {
    while (envp[envc] != NULL) envc++;
  }
  
  char *str_ptr = (char *)ustack_end;
  
  char *envp_strs[envc + 1];
  for (int i = envc - 1; i >= 0; i--) {
    size_t len = strlen(envp[i]) + 1;
    str_ptr -= len;
    strcpy(str_ptr, envp[i]);
    envp_strs[i] = str_ptr;
  }
  envp_strs[envc] = NULL;
  
  char *argv_strs[argc + 1];
  for (int i = argc - 1; i >= 0; i--) {
    size_t len = strlen(argv[i]) + 1;
    str_ptr -= len;
    strcpy(str_ptr, argv[i]);
    argv_strs[i] = str_ptr;
  }
  argv_strs[argc] = NULL;
  
  str_ptr = (char *)((uintptr_t)str_ptr & ~(sizeof(uintptr_t) - 1));
  
  uintptr_t *ptr = (uintptr_t *)str_ptr;
  
  ptr--;
  *ptr = 0;
  
  for (int i = envc - 1; i >= 0; i--) {
    ptr--;
    *ptr = (uintptr_t)envp_strs[i];
  }
  
  ptr--;
  *ptr = 0;
  
  for (int i = argc - 1; i >= 0; i--) {
    ptr--;
    *ptr = (uintptr_t)argv_strs[i];
  }
  
  ptr--;
  *ptr = argc;
  
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;
  
  pcb->cp = ucontext(NULL, kstack, (void *)entry);
  pcb->cp->GPRx = (uintptr_t)ptr;
  
  Log("context_uload: entry=%p, argc=%d, GPRx=%p", (void *)entry, argc, (void *)pcb->cp->GPRx);
#endif
}
