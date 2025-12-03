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
