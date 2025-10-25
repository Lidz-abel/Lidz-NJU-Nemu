#include <am.h>
#include <klib.h>
#include <klib-macros.h>
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

int printf(const char *fmt, ...) {
  char buf[1024]={'\0'};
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
    while(*(fmt+l)!='\0'&&((int)(*(fmt+l))>127||((int)(*(fmt+l))!=99&&(int)(*(fmt+l))!=100&&(int)(*(fmt+l))!=112&&(int)(*(fmt+l))!=115&&(int)(*(fmt+l))!=120)))l++;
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
        char buf[1024];
        int lbuf=0;
        int ZE=0;
        int width=0;
        long long temp=0;
        if(*(fmt+l)=='p')temp=(long long)(uintptr_t)va_arg(ap, void*);
        else if(*(fmt+l-1)=='l')temp=(long long)va_arg(ap, long long);
        else temp=(long long)va_arg(ap,int);
        for(int i=1;i<l;i++){
          if(*(fmt+l)=='\0')ZE=1;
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

#endif
