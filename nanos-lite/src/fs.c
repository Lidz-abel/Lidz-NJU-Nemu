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

enum { FD_STDIN, FD_STDOUT, FD_STDERR, FD_EVENTS, FD_FB, FD_DISPINFO };

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* VFS */
size_t serial_write(const void *buf, size_t offset, size_t len);
size_t events_read(void *buf, size_t offset, size_t len);
size_t dispinfo_read(void *buf, size_t offset, size_t len);
size_t fb_write(const void *buf, size_t offset, size_t len);

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
    [FD_STDIN] = {"stdin", 0, 0, invalid_read, invalid_write},
    [FD_STDOUT] = {"stdout", 0, 0, invalid_read, serial_write},
    [FD_STDERR] = {"stderr", 0, 0, invalid_read, serial_write},
    [FD_EVENTS] = {"/dev/events", 0, 0, events_read, invalid_write},
    [FD_FB] = {"/dev/fb", 0, 0, invalid_read, fb_write},
    [FD_DISPINFO] = {"/proc/dispinfo", 0, 0, dispinfo_read, invalid_write},
#include "files.h"
};

void init_fs() {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  file_table[FD_FB].size = cfg.width * cfg.height * 4; // 4 bytes per pixel
}

size_t file_load(int fd) { return file_table[fd].disk_offset; }
/********************************File System********************************/

int fs_open(const char *pathname, int flag, int modes) {
  int file_num = sizeof(file_table) / sizeof(Finfo);

  for (int i = 0; i < file_num; i++)
    if (strcmp(pathname, file_table[i].name) == 0) {
      file_table[i].open_offset = 0;
      return i;
    }

  panic("File %s does not exist.", pathname);
  return -1;
}

size_t fs_read(int fd, void *buf, size_t len) {
  if (fd == FD_EVENTS || fd == FD_DISPINFO) {
    // Log("fs_read special file fd=%d", fd);
    return file_table[fd].read(buf, 0, len);
  }

  size_t file_off = file_table[fd].open_offset;
  size_t file_size = file_table[fd].size;

  if (file_off >= file_size)
    return 0;

  if (file_off + len > file_size) {
    len = file_size - file_off;
  }

  ramdisk_read(buf, file_table[fd].disk_offset + file_off, len);
  file_table[fd].open_offset += len;
  return len;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  if (fd == FD_STDOUT || fd == FD_STDERR)
    return file_table[fd].write(buf, 0, len);

  if (fd == FD_FB) {
    int retlen = file_table[fd].write(buf, file_table[fd].open_offset, len);
    file_table[fd].open_offset += retlen;
    return retlen;
  }

  size_t file_off = file_table[fd].open_offset;
  size_t file_size = file_table[fd].size;

  if (file_off >= file_size)
    return 0;

  if (file_off + len > file_size) {
    len = file_size - file_off;
  }

  ramdisk_write(buf, file_table[fd].disk_offset + file_off, len);
  file_table[fd].open_offset += len;
  return len;
}

off_t fs_lseek(int fd, off_t offset, int whence) {
  off_t new_offset = 0;
  switch (whence) {
  case SEEK_SET:
    new_offset = offset;
    break;
  case SEEK_CUR:
    new_offset = file_table[fd].open_offset + offset;
    break;
  case SEEK_END:
    new_offset = file_table[fd].size + offset;
    break;
  default:
    panic("Invalid whence %d", whence);
  }

  if (new_offset < 0 || new_offset > file_table[fd].size) {
    // panic("Offset out of bounds");
    // For now, just clamp or allow? The user said
    // "注意偏移量不要越过文件的边界". Let's panic if it's out of bounds to be
    // safe and catch errors. Actually, lseek usually allows going past end, but
    // here we have fixed size. Let's clamp it? Or panic? "fs_read(),
    // fs_write()和fs_lseek()的时候, 注意偏移量不要越过文件的边界" I'll panic to
    // be strict as requested. But wait, file-test might test boundary
    // conditions. Let's look at file-test.c again. fseek(fp, 0, SEEK_END); ->
    // sets offset to size. So new_offset == size is allowed. fseek(fp, 500 * 5,
    // SEEK_SET); -> 2500. size is 5000. So valid range is [0, size].
    assert(new_offset >= 0 && new_offset <= file_table[fd].size);
  }

  file_table[fd].open_offset = new_offset;
  return new_offset;
}

int fs_close(int fd) {
  file_table[fd].open_offset = 0;

  return 0;
}