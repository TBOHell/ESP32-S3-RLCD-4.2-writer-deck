#include <cassert>
#include <random>
#include <vector>
#include "../Deck/panel.h"
// The panel maker's own packing, sent one band at a time.
static void reference(const uint8_t* row,uint8_t* out){
  static const uint8_t lut[4][4]={{0,0x80,0x40,0xC0},{0,0x20,0x10,0x30},{0,8,4,0xC},{0,2,1,3}};
  for(int sr=0;sr<4;sr++)for(int col=0,i=sr*75;col<300;col+=4,i++){
    out[i]=0;
    for(int k=0;k<4;k++)out[i]|=lut[k][(row[col+k]>>(sr*2))&3];
  }
}
int main(){
  std::mt19937 random(3);
  std::vector<uint8_t> buffer(304*50),expected(15000),panel(15000,0xaa);
  static PanelFrame f;
  for(int round=0;round<500;round++){
    // Change nothing, a few bytes, or everything.
    int changes=round==0||round%50==0?int(buffer.size()):random()%4;
    for(int i=0;i<changes;i++)buffer[changes>4?i:random()%buffer.size()]=random();
    for(int band=0;band<50;band++){
      reference(&buffer[band*304],&expected[band*300]);
      f.pack(band,&buffer[band*304]);
    }
    if(round==0)assert(f.first==0&&f.last==199); // The first picture is sent whole.
    if(!changes)assert(f.first>f.last);
    for(int i=f.first*75;i<(f.last+1)*75;i++)panel[i]=f.bytes[i];
    f.sent();
    assert(panel==expected);
  }
  return 0;
}
