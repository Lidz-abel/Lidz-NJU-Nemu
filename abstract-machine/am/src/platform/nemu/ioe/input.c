#include <am.h>
#include <nemu.h>
#include<stdint.h>

#define KEYDOWN_MASK 0x8000

void __am_input_keybrd(AM_INPUT_KEYBRD_T *kbd) {
  uint32_t key_code = inl(KBD_ADDR);
  if(key_code & KEYDOWN_MASK)kbd->keydown=1;
  else kbd->keydown=0;

  kbd->keycode=key_code&(~KEYDOWN_MASK);
  
}
