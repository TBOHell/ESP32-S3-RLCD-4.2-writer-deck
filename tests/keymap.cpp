#include "mock_controls.h"
int main(){
  // Report 1: modifiers and six keys with no reserved byte. Report 2: media keys.
  // Report 3: a bit for every key.
  const uint8_t map[]={
    0x05,1,0x09,6,0xa1,1,0x85,1,
    0x05,7,0x19,0xe0,0x29,0xe7,0x15,0,0x25,1,0x75,1,0x95,8,0x81,2,
    0x05,8,0x19,1,0x29,5,0x95,5,0x91,2,0x75,3,0x95,1,0x91,1,
    0x05,7,0x19,0,0x29,0xff,0x15,0,0x26,0xff,0,0x75,8,0x95,6,0x81,0,0xc0,
    0x05,12,0x09,1,0xa1,1,0x85,2,0x19,0,0x2a,0x3c,2,0x75,16,0x95,1,0x81,0,0xc0,
    0x05,1,0x09,6,0xa1,1,0x85,3,0x05,7,0x19,0,0x29,0x67,0x15,0,0x25,1,
    0x75,1,0x95,0x68,0x81,2,0xc0};
  Keymap m;
  m.parse(map,sizeof map);
  assert(m.fields.size()==3&&m.has(1)&&!m.has(2)&&m.has(3));
  uint8_t none[13]{};
  uint8_t a[7]={2,4,0,0,0,0,0};
  m.report(1,a,7);
  assert(keys==1&&lastSent.code==4&&lastSent.mods==2);
  m.report(1,a,7);
  assert(keys==1); // Still held.
  uint8_t ab[7]={2,4,5,0,0,0,0};
  m.report(1,ab,7);
  assert(keys==2&&lastSent.code==5);
  uint8_t back[7]={0,42,0,0,0,0,0};
  assert(!repeatHeld);
  m.report(1,back,7);
  assert(repeatHeld==repeatBit(42)&&lastSent.code==42);
  uint8_t other[13]{};
  other[1]=1;
  m.report(3,other,13); // Another report does not release it.
  assert(repeatHeld==repeatBit(42));
  m.report(3,none,13);
  m.report(1,none,7);
  assert(!repeatHeld);
  for(int k:{42,75,78,79,80,81,82})assert(repeatBit(k));
  for(int k=4;k<0xe0;k++){ // Every key that repeats is seen as held, and no other.
    uint8_t one[7]={0,uint8_t(k),0,0,0,0,0};
    m.report(1,one,7);
    assert(repeatHeld==repeatBit(k));
  }
  m.report(1,none,7);
  assert(!repeatHeld);
  keys=1;m.report(1,ab,7);keys=2; // Back to A and B held.
  uint8_t over[7]={0,1,1,1,1,1,1};
  m.report(1,over,7);
  m.report(1,none,6); // Too short to be this report.
  m.report(1,nullptr,7);
  m.report(1,ab,7);
  assert(keys==2);
  uint8_t media[2]={0xe9,0};
  m.report(2,media,2);
  assert(keys==2);
  // Shift stays held in report 1 while a key arrives in report 3.
  uint8_t shift[7]={2,0,0,0,0,0,0},bits[13]{};
  m.report(1,shift,7);
  bits[0x2c/8]=1<<(0x2c%8);
  m.report(3,bits,13);
  assert(keys==3&&lastSent.code==0x2c&&lastSent.mods==2);
  m.report(3,none,13);
  m.report(1,none,7);
  m.report(3,bits,13);
  assert(keys==4&&lastSent.mods==0);

  // The common eight-byte layout with a reserved byte and no report number.
  const uint8_t plain[]={0x05,1,0x09,6,0xa1,1,0x05,7,0x19,0xe0,0x29,0xe7,0x15,0,0x25,1,
    0x75,1,0x95,8,0x81,2,0x95,1,0x75,8,0x81,1,0x95,6,0x75,8,0x15,0,0x25,0x65,
    0x19,0,0x29,0x65,0x81,0,0xc0};
  m.parse(plain,sizeof plain);
  uint8_t b[8]={0,0,0x28,0,0,0,0,0};
  m.report(0,b,8);
  assert(m.fields.size()==2&&keys==5&&lastSent.code==0x28);

  // Damaged descriptions and reports must be harmless.
  std::mt19937 random(7);
  for(int i=0;i<20000;i++){
    std::vector<uint8_t> x(map,map+random()%(sizeof map+1));
    for(int k=random()%6;k--&&x.size();)x[random()%x.size()]=random();
    m.parse(x.data(),x.size());
    uint8_t r[16];
    for(auto& v:r)v=random();
    for(int id=0;id<4;id++)m.report(id,r,random()%17);
  }
  return 0;
}
