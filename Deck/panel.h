#pragma once
#include <cstdint>
#include <cstring>
// The picture as the panel stores it: 200 lines of 75 bytes, each line two pixels deep.
struct PanelFrame{
  static constexpr int lines=200,width=75,stride=304;
  uint8_t bytes[lines*width];
  int first=0,last=lines-1; // Lines that differ from what the panel shows. None if first>last.
  bool shown=false;
  // Packs one band of eight pixel rows from the drawing buffer into four panel lines.
  void pack(int band,const uint8_t* columns){
    for(int part=0;part<4;part++){
      uint8_t line[width];
      for(int i=0;i<width;i++){
        uint8_t out=0;
        for(int k=0;k<4;k++){
          uint8_t two=columns[i*4+k]>>(part*2)&3;
          out|=((two&1)<<1|two>>1)<<(6-2*k);
        }
        line[i]=out;
      }
      int at=band*4+part;
      uint8_t* old=bytes+at*width;
      if(shown&&!memcmp(old,line,width))continue;
      memcpy(old,line,width);
      if(at<first)first=at;
      if(at>last)last=at;
    }
  }
  void sent(){shown=true;first=lines;last=-1;}
};
