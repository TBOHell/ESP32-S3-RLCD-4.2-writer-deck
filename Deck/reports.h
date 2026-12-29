#pragma once
#include <atomic>
#include "policy.h"
std::atomic<uint8_t> repeatHeld{0}; // repeatBit of each key that is down. Set before the key is queued.
uint8_t lastKeys[6];
void report(uint8_t* b,size_t n){
  if(!b || n!=8 || b[1])return;
  for(int i=2;i<8;i++)if(b[i]>0&&b[i]<4)return;
  uint8_t down=0;
  for(int i=2;i<8;i++)down|=repeatBit(b[i]);
  repeatHeld=down;
  for(int i=2;i<8;i++){
    if(b[i]<4 || memchr(b+2,b[i],i-2) || memchr(lastKeys,b[i],6))continue;
    Key key{b[i],b[0]};
    if(!xQueueSend(keys,&key,0)) dropped=true;
  }
  memcpy(lastKeys,b+2,6);
}
