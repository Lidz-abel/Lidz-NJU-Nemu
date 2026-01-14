#include <elf.h>
#include <fs.h>
#include <proc.h>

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
  // 1. 加载 ELF 文件，获取入口地址
  uintptr_t entry = loader(pcb, filename);
  
  // 2. 分配用户栈 (32KB = 8 pages)
  void *ustack = new_page(8);
  void *ustack_end = ustack + 8 * PGSIZE;
  
  // 3. 在用户栈上设置 argc/argv/envp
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
  
  // 从栈顶开始放置字符串
  char *str_ptr = (char *)ustack_end;
  
  // 先计算所有字符串需要的空间并复制
  // 复制 envp 字符串
  char *envp_strs[envc + 1];
  for (int i = envc - 1; i >= 0; i--) {
    size_t len = strlen(envp[i]) + 1;
    str_ptr -= len;
    strcpy(str_ptr, envp[i]);
    envp_strs[i] = str_ptr;
  }
  envp_strs[envc] = NULL;
  
  // 复制 argv 字符串
  char *argv_strs[argc + 1];
  for (int i = argc - 1; i >= 0; i--) {
    size_t len = strlen(argv[i]) + 1;
    str_ptr -= len;
    strcpy(str_ptr, argv[i]);
    argv_strs[i] = str_ptr;
  }
  argv_strs[argc] = NULL;
  
  // 对齐到 sizeof(uintptr_t)
  str_ptr = (char *)((uintptr_t)str_ptr & ~(sizeof(uintptr_t) - 1));
  
  // 设置指针数组
  uintptr_t *ptr = (uintptr_t *)str_ptr;
  
  // envp NULL 终止符
  ptr--;
  *ptr = 0;
  
  // envp 指针数组
  for (int i = envc - 1; i >= 0; i--) {
    ptr--;
    *ptr = (uintptr_t)envp_strs[i];
  }
  
  // argv NULL 终止符
  ptr--;
  *ptr = 0;
  
  // argv 指针数组
  for (int i = argc - 1; i >= 0; i--) {
    ptr--;
    *ptr = (uintptr_t)argv_strs[i];
  }
  
  // argc
  ptr--;
  *ptr = argc;
  
  // 4. 创建内核栈区域
  Area kstack;
  kstack.start = (void *)pcb->stack;
  kstack.end = (void *)pcb->stack + STACK_SIZE;
  
  // 5. 创建用户进程上下文
  pcb->cp = ucontext(NULL, kstack, (void *)entry);
  
  // 6. 设置 GPRx 指向 argc 的位置
  pcb->cp->GPRx = (uintptr_t)ptr;
  
  Log("context_uload: entry=%p, argc=%d, GPRx=%p", (void *)entry, argc, (void *)pcb->cp->GPRx);
}
