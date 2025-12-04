#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

static int evtdev = -1;
static int fbdev = -1;
static int screen_w = 0, screen_h = 0;
struct timeval boot;
struct timeval systime;

static int fb_w = 0, fb_h = 0;
static int cv_w = 0, cv_h = 0;
static int ord_x = 0, ord_y = 0;
uint32_t NDL_GetTicks() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

int NDL_PollEvent(char *buf, int len) {
  if (evtdev == -1) {
    evtdev = open("/dev/events", 0, 0);
    printf("[NDL_PollEvent] Opened /dev/events, fd=%d\n", evtdev);
  }
  int ret = read(evtdev, buf, len);
  if (ret > 0) {
    printf("[NDL_PollEvent] read fd=%d, ret=%d, buf='%s'\n", evtdev, ret, buf);
  }
  return ret > 0 ? 1 : 0;
}

void NDL_OpenCanvas(int *w, int *h) {
  if (getenv("NWM_APP")) {
    int fbctl = 4;
    fbdev = 5;
    screen_w = *w;
    screen_h = *h;
    char buf[64];
    int len = sprintf(buf, "%d %d", screen_w, screen_h);
    // let NWM resize the window and create the frame buffer
    write(fbctl, buf, len);
    while (1) {
      // 3 = evtdev
      int nread = read(3, buf, sizeof(buf) - 1);
      if (nread <= 0)
        continue;
      buf[nread] = '\0';
      if (strcmp(buf, "mmap ok") == 0)
        break;
    }
    close(fbctl);
  }

  if (*w == 0 && *h == 0) {
    *w = fb_w;
    *h = fb_h;
  }
  if (*w > fb_w)
    *w = fb_w;
  if (*h > fb_h)
    *h = fb_h;
  cv_w = *w, cv_h = *h;

  ord_x = (fb_w - cv_w) / 2;
  ord_y = (fb_h - cv_h) / 2;
}

void NDL_DrawRect(uint32_t *pixels, int x, int y, int w, int h) {
  if (x == 0 && y == 0 && w == 0 && h == 0) {
    x = 0;
    y = 0;
    w = cv_w;
    h = cv_h;
  }
  if (fbdev == -1) {
    fbdev = open("/dev/fb", O_WRONLY, 0);
  }
  for (int i = 0; i < h; i++) {
    int offset = (ord_y + y + i) * fb_w + (ord_x + x);
    lseek(fbdev, offset * 4, SEEK_SET);
    write(fbdev, pixels + i * w, w * 4);
  }
}

void NDL_OpenAudio(int freq, int channels, int samples) {}

void NDL_CloseAudio() {}

int NDL_PlayAudio(void *buf, int len) { return 0; }

int NDL_QueryAudio() { return 0; }

int NDL_Init(uint32_t flags) {
  if (getenv("NWM_APP")) {
    evtdev = 3;
  }

  /* init time */
  gettimeofday(&boot, NULL);

  /* init fb */
  int fd = open("/proc/dispinfo", O_RDONLY, 0);
  char buf[64] = {0};
  int n = read(fd, buf, sizeof(buf));
  close(fd);
  printf("Read %d bytes: %s\n", n, buf);
  char *cur = buf;
  int flag = 1;
  fb_w = 0, fb_h = 0;
  while (*cur != 0) {
    // printf("flag is %d\n", flag);
    // printf("now cur is %c\n", *cur);
    if (*cur >= '0' && *cur <= '9') {
      if (flag)
        fb_w = fb_w * 10 + (*cur - '0');
      else
        fb_h = fb_h * 10 + (*cur - '0');
      // printf("now width is %d, height is %d\n", fb_w, fb_h);
    } else if (*cur == '\n')
      flag = 0;

    cur++;
    // printf("width is %d, height is %d\n", fb_w, fb_h);
  }

  printf("width is %d, height is %d\n", fb_w, fb_h);
  return 0;
}

void NDL_Quit() { boot.tv_sec = boot.tv_usec = 0; }
