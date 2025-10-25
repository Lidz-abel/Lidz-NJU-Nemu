#include <klib.h>
#include <klib-macros.h>
#include <stdint.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  size_t len = 0;
  while (s[len]) { len++; }
  return len;
}

char *strcpy(char *dst, const char *src) {
  char*pos=dst;
  char*ch=(char*)src;
  while(*ch!='\0') {
    *dst=*ch;
    dst++;
    ch++;
  }
  *dst='\0';
  return pos;
}

char *strncpy(char *dst, const char *src, size_t n) {
  char*pos=dst;
  char*ch=(char*)src;
  size_t i=0;
  while(i<n && *ch!='\0') {
    *dst=*ch;
    dst++;
    ch++;
    i++;
  }
  while(i<n) {
    *dst='\0';
    dst++;
    i++;
  }
  return pos;
}

char *strcat(char *dst, const char *src) {
  size_t len=strlen(dst);
  size_t n=strlen(src);
  int i=0;
  while(i<n) {
    dst[len+i]=src[i];
    i++;
  }
  dst[len+n]='\0';
  return dst;
}

int strcmp(const char *s1, const char *s2) {
  size_t len1=strlen(s1);
  size_t len2=strlen(s2);
  if(len1<len2)return -1;
  else if(len1>len2)return 1;
  else {
    for(int i=0;i<len1;i++){
      if(s1[i]<s2[i])return -1;
      else if(s1[i]>s2[i])return 1;
    }
    return 0;
  }
}

int strncmp(const char *s1, const char *s2, size_t n) {
  size_t len1=strlen(s1);
  size_t len2=strlen(s2);
  if(len1<=n && len2<=n)return strcmp(s1,s2);
  else if(len1>len2)return 1;
  else if(len1<len2)return -1;
  else{
    for(int i=0;i<n;i++){
      if(s1[i]<s2[i])return -1;
      else if(s1[i]>s2[i])return 1;
    }
    return 0;
  }
}

void *memset(void *s, int c, size_t n) {
  char* pos=(char*)s;
  unsigned char val=(unsigned char)c;
  for(int i=0;i<n;i++){
    *pos=val;
    pos++;
  }
  return s;
}

void *memmove(void *dst, const void *src, size_t n) {
char *d = (char*)dst;
  const char *s = (const char*)src;
  if (d < s) {
    // 从前往后复制
    for (size_t i = 0; i < n; i++) {
      d[i] = s[i];
    }
  } else if (d > s) {
    // 从后往前复制
    for (size_t i = n; i > 0; i--) {
      d[i-1] = s[i-1];
    }
  }
  return dst;
}

void *memcpy(void *out, const void *in, size_t n) {
  char *d = (char*)out;
  const char *s = (const char*)in;
  for (size_t i = 0; i < n; i++) {
    d[i] = s[i];
  }
  return out;
}

int memcmp(const void *s1, const void *s2, size_t n) {
  if(n==0)return 0;
  unsigned char*p1=(unsigned char*)s1;
  unsigned char*p2=(unsigned char*)s2;
  for(int i=0;i<n;i++){
    if(p1[i]<p2[i])return -1;
    else if(p1[i]>p2[i])return 1;
  }
  return 0;
}

#endif
