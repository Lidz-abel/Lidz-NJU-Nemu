#include <SDL.h>
#include <nterm.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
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
  /*
  // Debug: print that we received a command (to stderr for logging)
  char debug_buf[512];
  int debug_len = snprintf(debug_buf, sizeof(debug_buf),
                           "[DEBUG] sh_handle_cmd called with: '%s'\n",
                           cmd ? cmd : "(null)");
  write(2, debug_buf, debug_len);

  // Also print to terminal
  sh_printf("[DEBUG] sh_handle_cmd called with: '%s'\n", cmd ? cmd : "(null)");

  // Skip empty commands
  if (!cmd || !*cmd) {
    write(2, "[DEBUG] Empty command, returning\n", 33);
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
    write(2, "[DEBUG] No program found after tokenization\n", 44);
    sh_printf("[DEBUG] No program found after tokenization\n");
    return;
  }

  // Debug: print the program we're about to execute
  debug_len = snprintf(debug_buf, sizeof(debug_buf),
                       "[DEBUG] About to execve: '%s'\n", prog);
  write(2, debug_buf, debug_len);
  sh_printf("[DEBUG] About to execve: '%s'\n", prog);

  // Execute the program via execve
  //char *argv[] = {prog, NULL};
  //char *envp[] = {NULL};
  //execve(prog, argv, envp);
  execvp(prog, argv);
  // If execve returns, it failed
  sh_printf("Failed to execute: %s\n", prog);
  */

  char debug_buf[512];
  int debug_len = snprintf(debug_buf, sizeof(debug_buf),
                           "[DEBUG] sh_handle_cmd called with: '%s'\n",
                           cmd ? cmd : "(null)");
  write(2, debug_buf, debug_len);

  // Also print to terminal
  sh_printf("[DEBUG] sh_handle_cmd called with: '%s'\n", cmd ? cmd : "(null)");

  // Skip empty commands
  if (!cmd || !*cmd) {
    write(2, "[DEBUG] Empty command, returning\n", 33);
    sh_printf("[DEBUG] Empty command, returning\n");
    return;
  }

  // Parse command - extract program and arguments
  char cmdline[256];
  strncpy(cmdline, cmd, sizeof(cmdline) - 1);
  cmdline[sizeof(cmdline) - 1] = '\0';

  // 分割命令行参数
  char *argv[64]; // 最多支持63个参数 + NULL结束符
  int argc = 0;

  char *token = strtok(cmdline, " \t\n");
  while (token != NULL && argc < 63) {
    argv[argc++] = token;
    token = strtok(NULL, " \t\n");
  }
  argv[argc] = NULL; // execvp要求参数列表以NULL结尾

  if (argc == 0) {
    write(2, "[DEBUG] No program found after tokenization\n", 44);
    sh_printf("[DEBUG] No program found after tokenization\n");
    return;
  }

  // Debug: print the program we're about to execute
  debug_len = snprintf(debug_buf, sizeof(debug_buf),
                       "[DEBUG] About to execvp: '%s'\n", argv[0]);
  write(2, debug_buf, debug_len);
  sh_printf("[DEBUG] About to execvp: '%s'\n", argv[0]);

  // Execute the program via execvp (会自动在PATH中查找)
  execvp(argv[0], argv);
}

void builtin_sh_run() {

  setenv("PATH", "/bin", 0);

  // Debug: Confirm this function is called
  write(2, "[BUILTIN_SH_RUN] Starting built-in shell\n", 41);

  sh_banner();
  sh_prompt();

  write(2, "[BUILTIN_SH_RUN] Entering main loop\n", 36);

  while (1) {
    SDL_Event ev;
    if (SDL_PollEvent(&ev)) {
      if (ev.type == SDL_KEYUP || ev.type == SDL_KEYDOWN) {
        char ch = handle_key(&ev);

        // Debug: log every keypress
        if (ch != '\0') {
          char debug_buf[128];
          int len =
              snprintf(debug_buf, sizeof(debug_buf),
                       "[KEYPRESS] ch='%c' (0x%02x)\n", ch, (unsigned char)ch);
          write(2, debug_buf, len);
        }

        const char *res = term->keypress(ch);

        // Debug: log when keypress returns a result
        if (res) {
          char debug_buf[512];
          int len = snprintf(debug_buf, sizeof(debug_buf),
                             "[KEYPRESS RESULT] res='%s'\n", res);
          write(2, debug_buf, len);

          sh_handle_cmd(res);
          sh_prompt();
        }
      }
    }
    refresh_terminal();
  }
}
