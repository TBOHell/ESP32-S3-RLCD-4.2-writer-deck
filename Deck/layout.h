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
  // Sparse checkpoints at visual row boundaries, at least 512 bytes apart.
  // Rewrap at most one row before an edit (a line can look ahead to a space).
  size_t checkpoints[129]{};
  size_t count=1;
  void invalidate(size_t at=0){
    while(count>1 && checkpoints[count-1]+400>=at)--count;
  }
  size_t near(size_t pos)const{
    size_t n=count;
    while(n>1&&checkpoints[n-1]>=pos)--n;
    return n>1?checkpoints[n-2]:0;
  }
  size_t cachedTop(const std::string& s,size_t pos,int height=232){
    size_t history[16]{},row=0;
    size_t visible=height/stride;
    size_t begin=near(pos);
    for(size_t i=begin;i<=pos;i=next(s,i)){
      if(count<129 && i>=checkpoints[count-1]+512)checkpoints[count++]=i;
      history[row++%visible]=i;
    }
    if(begin&&row<visible)return top(s,pos,height);
    return row>visible?history[row%visible]:0;
  }
  size_t top(const std::string& s,size_t pos,int height=232) const {
    size_t history[16]{},row=0;
    size_t visible=height/stride;
    for(size_t i=0;i<=pos;i=next(s,i))history[row++%visible]=i;
    return row>visible?history[row%visible]:0;
  }
  size_t vertical(const std::string& s,size_t pos,bool up) const {
    size_t start=near(pos),prev=start,end=next(s,start);
    while(end<=pos){prev=start;start=end;end=next(s,start);}
    if((up&&!start)||(!up&&end>s.size()))return pos;
    int x=0;
    for(size_t i=start;i<pos;i++)x+=width[(unsigned char)s[i]];
    size_t dest=up?prev:end,limit=next(s,dest)-1;
    while(dest<limit&&x>=width[(unsigned char)s[dest]])x-=width[(unsigned char)s[dest++]];
    return dest;
  }
};
