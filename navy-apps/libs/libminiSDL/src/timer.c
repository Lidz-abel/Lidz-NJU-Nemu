#include <NDL.h>
#include <sdl-timer.h>
#include <stdio.h>

SDL_TimerID SDL_AddTimer(uint32_t interval, SDL_NewTimerCallback callback,
                         void *param) {
  return NULL;
}

int SDL_RemoveTimer(SDL_TimerID id) { return 1; }

uint32_t sdl_init_time = 0;

uint32_t SDL_GetTicks() {
  // SDL_GetTicks returns milliseconds since SDL_Init() was called
  return NDL_GetTicks() - sdl_init_time;
}

void SDL_Delay(uint32_t ms) {}
