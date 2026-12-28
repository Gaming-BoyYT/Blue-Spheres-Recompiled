#pragma once
#include <emscripten.h>
using SDL_AudioDeviceID=int;
inline int SDL_QueueAudio(int,const void *data,int bytes){
  EM_ASM({window.queueSound(HEAP16.subarray($0>>1,($0+$1)>>1));},data,bytes);
  return 0;
}
