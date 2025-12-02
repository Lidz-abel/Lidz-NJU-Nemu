#include <elf.h>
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

  // 2. 读取 ELF Header
  // 假设 ELF 文件位于 ramdisk 的起始位置 (偏移量为 0)
  ramdisk_read(&elf_hdr, 0, sizeof(Elf_Ehdr));

  // 3. 校验魔数 (Magic Number)
  // 确保读取的是一个合法的 ELF 文件
  assert(*(uint32_t *)elf_hdr.e_ident == 0x464c457f);

  // 4. 遍历程序头表 (Program Headers)
  for (int i = 0; i < elf_hdr.e_phnum; i++) {
    // 计算当前 Program Header 在文件中的偏移量
    size_t phoff = elf_hdr.e_phoff + i * elf_hdr.e_phentsize;

    // 从 ramdisk 读取当前的 Program Header
    ramdisk_read(&pro_hdr, phoff, sizeof(Elf_Phdr));

    // 5. 加载 PT_LOAD 类型的段
    if (pro_hdr.p_type == PT_LOAD) {
      // [核心修改]: 移除分页逻辑，直接读取
      // 将文件中的内容 (filesz) 直接读取到内存地址 (p_vaddr)
      ramdisk_read((void *)pro_hdr.p_vaddr, pro_hdr.p_offset, pro_hdr.p_filesz);

      // [核心修改]: 处理 BSS 段
      // 如果内存占用大小 (memsz) 大于文件大小 (filesz)，说明存在 .bss 段
      // 将剩余部分清零
      if (pro_hdr.p_memsz > pro_hdr.p_filesz) {
        memset((void *)(pro_hdr.p_vaddr + pro_hdr.p_filesz), 0,
               pro_hdr.p_memsz - pro_hdr.p_filesz);
      }
    }
  }

  // 6. 返回程序的入口地址
  return elf_hdr.e_entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %p", entry);
  ((void (*)())entry)();
}
