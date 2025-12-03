#include <NDL.h>
#include <stdio.h>

int main() {
  NDL_Init(0);
  uint32_t start = NDL_GetTicks();
  int count = 0;
  while (1) {
    uint32_t now = NDL_GetTicks();
    if (now - start >= 500) {
      printf("Hello from timer-test (%d)\n", ++count);
      start = now;
    }
  }
  NDL_Quit();
  return 0;
}
