#pragma once
#include <vector>
// Reads the parts of a HID report map that describe keys, so any report layout works.
struct KeyField{
  uint8_t id;
  bool array;
  uint32_t bit,size,count;
  int32_t base;
  std::vector<uint16_t> usages; // Zero marks a position that is not a key.
};
struct Keymap{
  struct Held{uint8_t id;uint8_t keys[32];};
  std::vector<KeyField> fields;
  std::vector<Held> held;
  bool has(uint8_t id)const{
    for(auto& f:fields)if(f.id==id)return true;
    return false;
  }
  void parse(const uint8_t* b,size_t n){
    struct Global{uint32_t page=0,size=0,count=0;int32_t base=0;uint8_t id=0;} g;
    std::vector<Global> stack;
    std::vector<uint32_t> usages;
    uint32_t low=0,bits[256]{};
    fields.clear();held.clear();
    for(size_t i=0;i<n;){
      uint8_t head=b[i++];
      if(head==0xfe){ // Long item: length, tag, data.
        if(i>=n)return;
        i+=2u+b[i];
        continue;
      }
      size_t len=(head&3)==3?4:head&3;
      if(len>n-i)return;
      uint32_t v=0;
      for(size_t k=0;k<len;k++)v|=uint32_t(b[i+k])<<(8*k);
      i+=len;
      switch(head&0xfc){
        case 0x04:g.page=v;break;
        case 0x14:g.base=len==1?int8_t(v):len==2?int16_t(v):int32_t(v);break;
        case 0x74:g.size=v;break;
        case 0x84:g.id=v;break;
        case 0x94:g.count=v;break;
        case 0xa4:if(stack.size()<8)stack.push_back(g);break;
        case 0xb4:if(stack.size()){g=stack.back();stack.pop_back();}break;
        case 0x08:if(usages.size()<1024)usages.push_back(len==4?v:g.page<<16|v);break;
        case 0x18:low=len==4?v:g.page<<16|v;break;
        case 0x28:{
          uint32_t high=len==4?v:g.page<<16|v;
          if(high>=low&&high-low<1024)
            for(uint32_t u=low;u<=high&&usages.size()<1024;u++)usages.push_back(u);
          break;
        }
        case 0x80:{
          if(g.size>32||g.count>1024)return;
          bool keys=false;
          KeyField f{g.id,!(v&2),bits[g.id],g.size,g.count,g.base,{}};
          if(!(v&1)&&g.size)for(auto u:usages){
            bool key=u>>16==7&&(u&0xffff)<256;
            keys|=key&&(u&0xffff)>3;
            f.usages.push_back(key?u&0xffff:0);
          }
          if(keys&&fields.size()<16)fields.push_back(f);
          bits[g.id]+=g.size*g.count;
        }
        [[fallthrough]];
        case 0x90:case 0xb0:case 0xa0:case 0xc0:usages.clear();low=0;break;
      }
    }
  }
  void report(uint8_t id,const uint8_t* b,size_t n){
    if(!b)return;
    uint8_t order[64],next[32]{};
    int fresh=0;
    bool known=false;
    Held* last=nullptr;
    for(auto& h:held)if(h.id==id)last=&h;
    if(!last){held.push_back(Held{id,{}});last=&held.back();}
    for(auto& f:fields){
      if(f.id!=id)continue;
      if(f.bit+f.size*f.count>n*8)return;
      known=true;
      for(uint32_t i=0;i<f.count;i++){
        uint32_t v=0,at=f.bit+i*f.size;
        for(uint32_t k=0;k<f.size;k++)v|=uint32_t(b[(at+k)/8]>>((at+k)%8)&1)<<k;
        uint32_t slot=f.array?v-uint32_t(f.base):i;
        if((!f.array&&!v)||slot>=f.usages.size())continue;
        uint8_t key=f.usages[slot];
        if(f.array&&key>0&&key<4)return; // Too many keys at once.
        if(key<4||next[key/8]>>(key%8)&1)continue;
        next[key/8]|=1<<(key%8);
        if(key<0xe0&&!(last->keys[key/8]>>(key%8)&1)&&fresh<64)order[fresh++]=key;
      }
    }
    if(!known)return;
    memcpy(last->keys,next,32);
    uint8_t mods=0;
    uint8_t down=0;
    for(auto& h:held){
      mods|=h.keys[28]; // Modifiers may arrive in a report of their own.
      for(int k:{42,79,80,81,82})if(h.keys[k/8]>>(k%8)&1)down|=repeatBit(k);
    }
    repeatHeld=down;
    for(int i=0;i<fresh;i++){
      Key key{order[i],mods};
      if(!xQueueSend(keys,&key,0))dropped=true;
    }
  }
};
