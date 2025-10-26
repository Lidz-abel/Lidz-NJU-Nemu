#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>
#include<stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

static char numChar[] = "0123456789ABCDEF";
#define Max_fmt 2048

int printf(const char *fmt, ...) 
{
    char buffer[Max_fmt] = {'\0'};
    int len = 0;
    va_list ap;
    va_start(ap, fmt);
    len = vsprintf(buffer, fmt, ap);
    for (int i = 0; i < len; i++) {
        putch(buffer[i]);
    }
    va_end(ap);
    return len;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
    int length = 0;
    char buf[Max_fmt];
    
    while (*fmt != '\0') {
        if (*fmt != '%') {
            // 处理普通字符
            out[length++] = *fmt;
            fmt++;
            continue;
        }
        
        // 处理格式说明符
        fmt++;
        switch (*fmt) {
            case 'd': {
                int num_len = 0;
                int value = va_arg(ap, int);
                if (value == 0) {
                    out[length++] = '0';
                } else {
                    if (value < 0) {
                        out[length++] = '-';
                        value = -value;
                    }
                    for (num_len = 0; value; value /= 10, num_len++) {
                        buf[num_len] = numChar[value % 10];
                    }
                    for (int j = num_len - 1; j >= 0; j--) {
                        out[length++] = buf[j];
                    }
                }
                break;
            }
            case 'u': {
                int unumLen = 0;
                uint32_t uvalue = va_arg(ap, uint32_t);  // 重命名变量
                if (uvalue == 0) {
                    out[length++] = '0';
                } else {
                    while (uvalue > 0) {
                        buf[unumLen++] = '0' + (uvalue % 10);
                        uvalue /= 10;
                    }
                }
                for (int i = unumLen - 1; i >= 0; i--) {
                    out[length++] = buf[i];
                }
                break;
            }
            case 'c': {
                char c = (char)va_arg(ap, int);
                out[length++] = c;
                break;
            }
            case 's': {
                char* s = va_arg(ap, char*);
                if (s == NULL) {
                    s = "(null)";
                }
                for (int i = 0; s[i] != '\0'; i++) {
                    out[length++] = s[i];
                }
                break;
            }
            case 'x': {
                unsigned int xvalue = va_arg(ap, unsigned int);  // 重命名变量
                if (xvalue == 0) {
                    out[length++] = '0';
                } else {
                    int j;
                    for (j = 0; xvalue; xvalue >>= 4, j++) {
                        buf[j] = numChar[xvalue & 0xf];
                    }
                    for (int i = j - 1; i >= 0; i--) {
                        out[length++] = buf[i];
                    }
                }
                break;
            }
            case 'p': {
                out[length++] = '0';
                out[length++] = 'x';
                uint32_t addr = va_arg(ap, uint32_t);
                int addr_len = 0;  // 重命名变量
                for (addr_len = 0; addr; addr /= 16, addr_len++) {
                    buf[addr_len] = numChar[addr % 16];
                }
                for (int i = addr_len - 1; i >= 0; i--) {
                    out[length++] = buf[i];
                }
                break;
            }
            case '%': {
                // 处理 %% 情况
                out[length++] = '%';
                break;
            }
            default: {
                // 未知格式说明符，原样输出 % 和字符
                out[length++] = '%';
                out[length++] = *fmt;
                break;
            }
        }
        fmt++;
    }
    out[length] = '\0';  // 修正语法错误
    return length;
}

int sprintf(char *out, const char *fmt, ...) 
{
    int len = 0;
    va_list ap;
    va_start(ap, fmt);
    len = vsprintf(out, fmt, ap);
    va_end(ap);
    return len;
}

int snprintf(char *out, size_t n, const char *fmt, ...) 
{
  return 0;
}

#endif

