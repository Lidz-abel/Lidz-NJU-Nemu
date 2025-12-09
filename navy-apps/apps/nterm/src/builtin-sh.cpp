#include <SDL.h>
#include <nterm.h>
#include <stdarg.h>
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
  // Debug: print that we received a command
  sh_printf("[DEBUG] sh_handle_cmd called with: '%s'\n", cmd ? cmd : "(null)");

  // Skip empty commands
  if (!cmd || !*cmd) {
    sh_printf("[DEBUG] Empty command, returning\n");
    return;
  }

  // Parse command - extract first token (program path)
  char cmdline[256];
  strncpy(cmdline, cmd, sizeof(cmdline) - 1);
  cmdline[sizeof(cmdline) - 1] = '\0';

  // Simple tokenization - get first word
  char *prog = strtok(cmdline, " \t\n");
  if (!prog) {
    sh_printf("[DEBUG] No program found after tokenization\n");
    return;
  }

  // Debug: print the program we're about to execute
  sh_printf("[DEBUG] About to execve: '%s'\n", prog);

  // Execute the program via execve
  char *argv[] = {prog, NULL};
  char *envp[] = {NULL};
  execve(prog, argv, envp);

  // If execve returns, it failed
  sh_printf("Failed to execute: %s\n", prog);
}

void builtin_sh_run() {
  sh_banner();
  sh_prompt();

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        const char *res = term->keypress(handle_key(&ev));
        if (res) {
          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
