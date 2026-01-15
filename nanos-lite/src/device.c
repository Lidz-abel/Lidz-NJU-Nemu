#include <common.h>
#include <proc.h>

#if defined(MULTIPROGRAM) && !defined(TIME_SHARING)
#define MULTIPROGRAM_YIELD() yield()
#else
#define MULTIPROGRAM_YIELD()
#endif

#define NAME(key) [AM_KEY_##key] = #key,

static const char *keyname[256]
    __attribute__((used)) = {[AM_KEY_NONE] = "NONE", AM_KEYS(NAME)};

// PA4.5: PCB数组的外部声明（在proc.c中定义）
extern PCB pcb[4];

size_t serial_write(const void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  for (size_t i = 0; i < len; i++) {
    putch(((char *)buf)[i]);
  }
  return len;
}

size_t events_read(void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  AM_INPUT_KEYBRD_T ev = io_read(AM_INPUT_KEYBRD);
  if (ev.keycode == AM_KEY_NONE) {
    return 0;
  }

  // PA4.5: 处理F1/F2/F3按键切换前台程序
  if (ev.keydown) {
    switch (ev.keycode) {
      case AM_KEY_F1:
        set_fg_pcb(&pcb[0]);  // 切换到NTerm
        break;
      case AM_KEY_F2:
        set_fg_pcb(&pcb[1]);  // 切换到Flappy Bird
        break;
      case AM_KEY_F3:
        set_fg_pcb(&pcb[2]);  // 切换到NSlider
        break;
    }
  }

  const char *key_name = keyname[ev.keycode];
  const char *event_type = ev.keydown ? "kd" : "ku";

  int ret = snprintf(buf, len, "%s %s\n", event_type, key_name);
  Log("[events_read] keycode=%d, keydown=%d, event='%s %s'", ev.keycode,
      ev.keydown, event_type, key_name);
  return ret;
}

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  int ret = snprintf(buf, len, "WIDTH:%d\nHEIGHT:%d\n", cfg.width, cfg.height);
  return ret;
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  MULTIPROGRAM_YIELD();
  AM_GPU_CONFIG_T cfg = io_read(AM_GPU_CONFIG);
  int width = cfg.width;

  // offset is in bytes, each pixel is 4 bytes
  int pixel_offset = offset / 4;
  int x = pixel_offset % width;
  int y = pixel_offset / width;

  // len is in bytes, convert to number of pixels
  int num_pixels = len / 4;

  io_write(AM_GPU_FBDRAW, x, y, (void *)buf, num_pixels, 1, true);
  return len;
}

void init_device() {
  Log("Initializing devices...");
  ioe_init();
}
