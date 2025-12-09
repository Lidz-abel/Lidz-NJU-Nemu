#include <SDL.h>
#include <nterm.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

char handle_key(SDL_Event *ev);

static void sh_printf(const char *format, ...) {
  static char buf[256] = {};
  va_list ap;
  va_start(ap, format);
  int len = vsnprintf(buf, 256, format, ap);
  va_end(ap);
  term->write(buf, len);
}

static void sh_banner() {
  sh_printf("Built-in Shell in NTerm (NJU Terminal)\n\n");
}

static void sh_prompt() { sh_printf("sh> "); }

static void sh_handle_cmd(const char *cmd) {
  // Skip empty commands
  if (!cmd || !*cmd) {
    return;
  }

  // Parse command - extract first token (program name)
  char cmdline[256];
  strncpy(cmdline, cmd, sizeof(cmdline) - 1);
  cmdline[sizeof(cmdline) - 1] = '\0';

  // Simple tokenization - get first word
  char *prog = strtok(cmdline, " \t\n");
  if (!prog) {
    return;
  }

  // Execute the program via execvp (searches in PATH)
  char *argv[] = {prog, NULL};
  char *envp[] = {NULL};
  execvp(prog, argv);

  // If execvp returns, it failed
  sh_printf("Failed to execute: %s\n", prog);
}

void builtin_sh_run() {
  // Set PATH environment variable so we can use program names without full
  // paths
  setenv("PATH", "/bin", 0);

  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        char ch = handle_key(&ev);

        const char *res = term->keypress(ch);

        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
