#include <NDL.h>
#include <SDL.h>
#include <string.h>

#define keyname(k) #k,

static const char *keyname[] = {"NONE", _KEYS(keyname)};
static uint8_t sdl_keystate[256] = {0};

int SDL_PushEvent(SDL_Event *ev) { return 0; }

int SDL_PollEvent(SDL_Event *ev) {
  char buf[64];
  int len = NDL_PollEvent(buf, sizeof(buf) - 1);
  if (len <= 0) {
    return 0;
  }
  buf[len] = '\0';

  char *p = strchr(buf, '\n');
  if (p)
    *p = '\0';

  // printf("[SDL_PollEvent] Received: '%s'\n", buf);

  // Parse event format: "kd KEYNAME" or "ku KEYNAME"
  char *key_event = buf;
  if (key_event[0] == 'k') {
    if (key_event[1] == 'd') {
      ev->type = SDL_KEYDOWN;
    } else if (key_event[1] == 'u') {
      ev->type = SDL_KEYUP;
    } else {
      return 0;
    }

    // Skip "kd " or "ku " prefix
    char *key_name = key_event + 3;

    // Match keyname
    int array_size = sizeof(keyname) / sizeof(keyname[0]);
    for (int i = 0; i < array_size; i++) {
      if (strcmp(key_name, keyname[i]) == 0) {
        ev->key.keysym.sym = i;

        // Update key state
        if (ev->type == SDL_KEYDOWN) {
          sdl_keystate[i] = 1;
        } else if (ev->type == SDL_KEYUP) {
          sdl_keystate[i] = 0;
        }

        return 1;
      }
    }
  }

  return 0;
}

int SDL_WaitEvent(SDL_Event *ev) {
  while (SDL_PollEvent(ev) == 0)
    ;
  return 1;
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  return 0;
}

uint8_t *SDL_GetKeyState(int *numkeys) {
  SDL_Event ev;
  // Just poll once to ensure events are processed and state is updated.
  // We don't need to do anything with the event here because SDL_PollEvent
  // updates sdl_keystate.
  SDL_PollEvent(&ev);
  return sdl_keystate;
}