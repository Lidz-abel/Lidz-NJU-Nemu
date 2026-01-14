#include <assert.h>
#include <stdint.h>
#include <stdlib.h>

int main(int argc, char *argv[], char *envp[]);
extern char **environ;

void call_main(uintptr_t *args) {
  // 从栈上解析 argc/argv/envp
  // 栈布局: argc, argv[0], argv[1], ..., NULL, envp[0], envp[1], ..., NULL
  int argc = (int)args[0];
  char **argv = (char **)(args + 1);
  
  // 找到 envp: 跳过 argv 数组和 NULL 终止符
  char **envp = argv + argc + 1;
  
  // 设置环境变量
  environ = envp;
  
  int ret = main(argc, argv, envp);
  exit(ret);
  assert(0);
}
