#pragma once
#include <string>
struct Layout {
  int width[128]{};
  int margin=14, stride=21;
  size_t next(const std::string& s,size_t i) const {
    int available=400-2*margin;
    size_t space=i,start=i;
    while(i<s.size()){
      unsigned char c=s[i];
      if(c=='\n')return i+1;
      if(width[c]>available && i>start)return space>start?space:i;
      available-=width[c];
      if(c==' ')space=i+1;
      ++i;
    }
    return s.size()+1;
  }
  size_t top(const std::string& s,size_t pos,int height=232) const {
    size_t history[16]{},row=0;
    size_t visible=height/stride;
    for(size_t i=0;i<=pos;i=next(s,i))history[row++%visible]=i;
    return row>visible?history[row%visible]:0;
  }
  size_t vertical(const std::string& s,size_t pos,bool up) const {
    size_t prev=0,start=0,end=next(s,0);
    while(end<=pos){prev=start;start=end;end=next(s,start);}
    if((up&&!start)||(!up&&end>s.size()))return pos;
    int x=0;
    for(size_t i=start;i<pos;i++)x+=width[(unsigned char)s[i]];
    size_t dest=up?prev:end,limit=next(s,dest)-1;
    while(dest<limit&&x>=width[(unsigned char)s[dest]])x-=width[(unsigned char)s[dest++]];
    return dest;
  }
};
