#include <fs.h>

typedef size_t (*ReadFn)(void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn)(const void *buf, size_t offset, size_t len);

extern size_t ramdisk_read(void *buf, size_t offset, size_t len);
extern size_t ramdisk_write(const void *buf, size_t offset, size_t len);

typedef struct {
  char *name;
  size_t size;
  size_t disk_offset;
  ReadFn read;
  WriteFn write;
  size_t open_offset;
} Finfo;

enum { FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB };

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
    [FD_STDIN] = {"stdin", 0, 0, invalid_read, invalid_write},
    [FD_STDOUT] = {"stdout", 0, 0, invalid_read, invalid_write},
    [FD_STDERR] = {"stderr", 0, 0, invalid_read, invalid_write},
#include "files.h"
};

void init_fs() {
  // TODO: initialize the size of /dev/fb
}

int fs_open(const char *pathname, int flags, int mode) {
  int i;
  for (i = 0; i < sizeof(file_table) / sizeof(Finfo); i++) {
    if (strcmp(file_table[i].name, pathname) == 0) {
      file_table[i].open_offset = 0;
      return i;
    }
  }
  panic("File not found: %s", pathname);
  return -1;
}

size_t fs_read(int fd, void *buf, size_t len) {
  Finfo *f = &file_table[fd];
  if (f->read == NULL) {
    // Regular file
    if (f->open_offset + len > f->size) {
      len = f->size - f->open_offset;
    }
    ramdisk_read(buf, f->disk_offset + f->open_offset, len);
    f->open_offset += len;
    return len;
  } else {
    // Device file with custom read function
    return f->read(buf, f->open_offset, len);
  }
}

size_t fs_write(int fd, const void *buf, size_t len) {
  Finfo *f = &file_table[fd];
  if (f->write == NULL) {
    // Regular file (write not supported for now, or use ramdisk_write if
    // needed) For now, let's assume we can write to ramdisk if needed, but
    // usually we don't write to regular files in this lab yet? The lab guide
    // says "write to regular file is not supported", but let's implement it for
    // completeness if we want, or just ignore/panic. However, the prompt
    // implies we need fs_write. Let's implement it similar to read.
    if (f->open_offset + len > f->size) {
      // In a real FS, we would extend the file. Here, we can't easily extend.
      // Let's just clamp to size or allow overwriting within bounds.
      // For simplicity and safety in this static FS:
      len = f->size - f->open_offset;
    }
    ramdisk_write(buf, f->disk_offset + f->open_offset, len);
    f->open_offset += len;
    return len;
  } else {
    // Device file
    return f->write(buf, f->open_offset, len);
  }
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  Finfo *f = &file_table[fd];
  switch (whence) {
  case SEEK_SET:
    f->open_offset = offset;
    break;
  case SEEK_CUR:
    f->open_offset += offset;
    break;
  case SEEK_END:
    f->open_offset = f->size + offset;
    break;
  default:
    panic("Invalid whence: %d", whence);
  }
  // Clamp offset to file size? Standard lseek allows seeking past end.
  // But for read/write we check bounds. Let's keep it simple.
  return f->open_offset;
}

int fs_close(int fd) { return 0; }
