#include <NDL.h>
#include <SDL.h>
#include <string.h>

#define keyname(k) #k,

static const char *keyname[] = {"NONE", _KEYS(keyname)};
static uint8_t sdl_keystate[256] = {0};

int SDL_PushEvent(SDL_Event *ev) { return 0; }

int SDL_PollEvent(SDL_Event *ev) {
  char buf[64];
  // Non-blocking: return 0 immediately if no event
  if (!NDL_PollEvent(buf, sizeof(buf))) {
    return 0;
  }

  char *p = strchr(buf, '\n');
  if (p)
    *p = '\0';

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
    for (int i = 0; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
      if (strcmp(key_name, keyname[i]) == 0) {
        ev->key.keysym.sym = i;
        return 1;
      }
    }
  }

  return 0;
}

int SDL_WaitEvent(SDL_Event *event) {
  char buf[64];
  while (1) {
    if (NDL_PollEvent(buf, sizeof(buf))) {
      char *p = strchr(buf, '\n');
      if (p)
        *p = '\0';

      // Parse event format: "kd KEYNAME" or "ku KEYNAME"
      char *key_event = buf;
      if (key_event[0] == 'k') {
        if (key_event[1] == 'd') {
          event->type = SDL_KEYDOWN;
        } else if (key_event[1] == 'u') {
          event->type = SDL_KEYUP;
        } else {
          continue;
        }

        // Skip "kd " or "ku " prefix
        char *key_name = key_event + 3;

        // Match keyname
        for (int i = 0; i < sizeof(keyname) / sizeof(keyname[0]); i++) {
          if (strcmp(key_name, keyname[i]) == 0) {
            event->key.keysym.sym = i;
            return 1;
          }
        }
      }
    }
  }
  return 0;
}

int SDL_PeepEvents(SDL_Event *ev, int numevents, int action, uint32_t mask) {
  return 0;
}

uint8_t *SDL_GetKeyState(int *numkeys) {
  SDL_Event ev;
  int event_count = 0;
  // Process ALL pending events, not just one
  while (SDL_PollEvent(&ev)) {
    event_count++;
    switch (ev.type) {
    case SDL_KEYUP:
      printf("[SDL_GetKeyState] KEYUP: key=%d\n", ev.key.keysym.sym);
      sdl_keystate[ev.key.keysym.sym] = 0;
      break;

    case SDL_KEYDOWN:
      printf("[SDL_GetKeyState] KEYDOWN: key=%d\n", ev.key.keysym.sym);
      sdl_keystate[ev.key.keysym.sym] = 1;
      break;

    default:
      break;
    }
  }
  if (event_count > 0) {
    printf("[SDL_GetKeyState] Processed %d events\n", event_count);
  }
  return sdl_keystate;
}