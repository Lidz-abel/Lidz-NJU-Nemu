#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>
#include<stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)
/*
int printf(const char *fmt, ...) {
  char buf[8192]={'\0'};
  int len=0;
  va_list ap;
  va_start(ap, fmt);
  len=vsprintf(buf, fmt, ap);
  va_end(ap);
  for(int i=0;i<len;i++){
    putch(buf[i]);
  }
  return len;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  int len=0;
  while((*fmt)!='\0'){
    while((*fmt)!='\0'&&(*fmt)!='%'){
      *(out+len)=*fmt;
      len++;
      fmt++;
    }
    if((*fmt)=='\0')break;
    int l=0;
    while(*(fmt+l)!='\0'&&(((int)(*(fmt+l))!=99&&(int)(*(fmt+l))!=100&&(int)(*(fmt+l))!=112&&(int)(*(fmt+l))!=115&&(int)(*(fmt+l))!=120)))l++;
    switch(*(fmt+l)){
      case 'c':
      {
        char tmp=(char)va_arg(ap, int);
        *(out+len)=tmp;
        len++;
        break;
      }
      case 's':
      {
        char* tmp=(char*)va_arg(ap, char*);
        while(*tmp!='\0'){
          *(out+len)=*tmp;
          len++;
          tmp++;
        }
        break;
      }
      case 'd':
      case 'x':
      case 'p':
      {
        int s=0;
        if(*(fmt+l)=='d')s=10;
        else if(*(fmt+l)=='x')s=16;
        else if(*(fmt+l)=='p')s=16;
        char buf[8196];
        int lbuf=0;
        int ZE=0;
        int width=0;
        long long temp=0;
        if(*(fmt+l)=='p')temp=va_arg(ap, uint32_t);
        else if(*(fmt+l-1)=='l')temp=(long long)va_arg(ap, long long);
        else temp=(long long)va_arg(ap,int);
        for(int i=1;i<l;i++){
          if(*(fmt+i)=='\0')ZE=1;
          width=width*10+(*(fmt+i))-'0';
        }
        while(temp){
          long long digit=temp%s;
          //may be <0also need to be discussed
          if(digit<10)buf[lbuf++]=digit+'0';
          else buf[lbuf++]=digit-10+'a';
          temp/=s;
        }
        while(lbuf<width){
          if(ZE==1)buf[lbuf++]='0';
          else buf[lbuf++]=' ';
        }
        lbuf--;
        while(lbuf>=0){
          *(out+len)=buf[lbuf];
          len++;
          lbuf--;
        }
        break;
      }
    }
    fmt+=l+1;
  }
  *(out+len)='\0';
  return len;
}

int sprintf(char *out, const char *fmt, ...) {
  int len=0;
  va_list ap;
  va_start(ap, fmt);
  len=vsprintf(out, fmt, ap);
  va_end(ap);
  return len;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  return 0;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  return 0; 
}
*/
static void reverse(char *s, int len) {
    if (len <= 0) return;
    char *end = s + len - 1;
    char tmp;
    while (s < end) {
        tmp = *s;
        *s = *end;
        *end = tmp;
        s++;
        end--;
    }
}

/* itoa convert int to string under base. return string length */
static int itoa(int n, char *s, int base) {
    assert(base <= 16);
    
    int i = 0;
    unsigned int un;  // 使用无符号数避免溢出
    
    // 处理负数（仅十进制）
    if (base == 10 && n < 0) {
        un = (unsigned int)(-n);
        s[i++] = '-';
    } else {
        un = (unsigned int)n;
    }
    
    // 处理0的情况
    if (un == 0) {
        s[i++] = '0';
    } else {
        // 转换数字
        do {
            unsigned int digit = un % base;
            if (digit < 10) 
                s[i++] = '0' + digit;
            else 
                s[i++] = 'a' + digit - 10;
            un /= base;
        } while (un > 0);
        
        // 反转数字部分
        if (s[0] == '-') {
            // 如果有负号，反转负号后面的部分
            reverse(s + 1, i - 1);
        } else {
            reverse(s, i);
        }
    }
    
    s[i] = '\0';
    return i;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
    char *start = out;
    
    for (; *fmt != '\0'; ++fmt) {
        if (*fmt != '%') {
            *out++ = *fmt;
        } else {
            switch (*(++fmt)) {
                case '%': 
                    *out++ = '%'; 
                    break;
                    
                case 'c': {
                    char c = (char)va_arg(ap, int);
                    *out++ = c;
                    break;
                }
                    
                case 'd': 
                    out += itoa(va_arg(ap, int), out, 10); 
                    break;
                    
                case 's': {
                    char *s = va_arg(ap, char*);
                    if (s == NULL) s = "(null)";
                    while (*s) {
                        *out++ = *s++;
                    }
                    break;
                }
                    
                case 'x': 
                    out += itoa(va_arg(ap, int), out, 16); 
                    break;
                    
                case 'p': {
                    // 指针格式
                    *out++ = '0';
                    *out++ = 'x';
                    void *ptr = va_arg(ap, void*);
                    // 将指针转换为整数输出
                    uintptr_t addr = (uintptr_t)ptr;
                    // 简化处理：按十六进制输出
                    char buf[32];
                    int len = itoa((int)addr, buf, 16);
                    for (int i = 0; i < len; i++) {
                        *out++ = buf[i];
                    }
                    break;
                }
                    
                default:
                    // 未知格式，原样输出
                    *out++ = '%';
                    *out++ = *fmt;
                    break;
            }
        }
    }
    
    *out = '\0';
    return out - start;
}

int sprintf(char *out, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int len = vsprintf(out, fmt, ap);
    va_end(ap);
    return len;
}

int printf(const char *fmt, ...) {
    char buf[8192] = {'\0'};
    int len = 0;
    va_list ap;
    va_start(ap, fmt);
    len = vsprintf(buf, fmt, ap);
    va_end(ap);
    for (int i = 0; i < len; i++) {
        putch(buf[i]);
    }
    return len;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
    return 0;
}

int vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
    return 0; 
}

#endif

