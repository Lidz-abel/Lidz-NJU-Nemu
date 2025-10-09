/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <string.h>
// this should be enough
static char buf[65536] = {};
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format =
"#include <stdio.h>\n"
"int main() { "
"  unsigned result = %s; "
"  printf(\"%%u\", result); "
"  return 0; "
"}";

static void gen_num(void);
static void gen_operator(void);
static void gen_expr(int depth);
static void gen_rand_expr(void);


static void gen_rand_expr() {
    // 清空缓冲区
    buf[0] = '\0';
    gen_expr(0);
}

static void gen_expr(int depth) {
    // 限制递归深度，避免表达式过长
    if (depth > 10) {
        gen_num();
        return;
    }

    switch (rand() % 6) {
        case 0: case 1:
            // 50% 概率生成数字
            gen_num();
            break;
        case 2: case 3:
            // 33% 概率生成括号表达式
            strcat(buf, "(");
            gen_expr(depth + 1);
            strcat(buf, ")");
            break;
        case 4:
            // 一元运算符
            if (rand() % 2 == 0) {
                strcat(buf, "-");
            }
            gen_expr(depth + 1);
            break;
        case 5:
            // 二元运算符
            gen_expr(depth + 1);
            gen_operator();
            gen_expr(depth + 1);
            break;
    }
}

static void gen_num() {
    char num_str[32];
    if (rand() % 3 == 0) {
        // 十六进制数字
        sprintf(num_str, "0x%x", rand() % 256);
    } else {
        // 十进制数字
        sprintf(num_str, "%u", (unsigned)(rand() % 100 + 1)); // 1-100，避免0
    }
    strcat(buf, num_str);
}

static void gen_operator() {
    char* ops[] = {"+", "-", "*","/"};  // 避免除法，防止除0
    strcat(buf, ops[rand() % 4]);
}

int main(int argc, char *argv[]) {
  int seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop);
  }
  int i;
  for (i = 0; i < loop; i ++) {
    gen_rand_expr();

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0) continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);
    
    printf("%u %s\n", result, buf);
  }
  return 0;
}
