#pragma once
#include "utf8.h"
#include <algorithm>
struct Layout {
  int width[128]{};
  int margin=14, stride=21;
  int (*extendedWidth)(uint32_t)=nullptr;
  struct Glyph {size_t end;uint32_t cp;int pixels;};
  Glyph glyph(utf8::Text s,size_t i)const{
    uint32_t cp=(unsigned char)s[i];
    if(cp<128&&(i+1==s.size()||(unsigned char)s[i+1]<128)&&cp!='\t')
      return {i+1,cp,width[cp]};
    size_t j=i;
    cp=utf8::take(s,j);
    const size_t end=utf8::next(s,i);
    if(j<end){
      uint32_t mark=utf8::take(s,j);
      uint32_t combined=utf8::compose(cp,mark);
      cp=combined&&j==end?combined:utf8::invalid;
    }
    int pixels=cp==9?4*width[32]:cp<128?width[cp]:
      (extendedWidth?extendedWidth(cp):0);
    if(pixels<=0&&cp!='\n'){cp=utf8::invalid;pixels=std::max(1,width['?']);}
    return {end,cp,pixels};
  }
  size_t next(const std::string& s,size_t i,size_t* inspected=nullptr)const{
    int available=400-2*margin;
    size_t space=i,start=i;
    while(i<s.size()){
      auto g=glyph(s,i);
      if(inspected)*inspected=std::max(*inspected,g.end);
      if(g.cp=='\n'||g.cp==0x2028||g.cp==0x2029)return g.end;
      // A space may hang past the margin, so the word before it stays.
      if(g.cp==' '||g.cp==9||g.cp==0x3000)space=g.end;
      if(g.pixels>available&&i>start)return space>start?space:i;
      available-=g.pixels;
      i=g.end;
    }
    if(inspected)*inspected=s.size();
    return s.size()+1;
  }
  // Sparse checkpoints at visual row boundaries, at least 512 bytes apart.
  // Rewrap at most one row before an edit (a line can look ahead to a space).
  size_t checkpoints[129]{},inspectedTo[129]{};
  size_t count=1;
  void invalidate(size_t at=0){
    while(count>1 && inspectedTo[count-1]>=at)--count;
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
    size_t inspected=begin;
    for(size_t i=begin;i<=pos;i=next(s,i,&inspected)){
      if(count<129&&i>=checkpoints[count-1]+512){
        checkpoints[count]=i;
        inspectedTo[count++]=inspected;
      }
      history[row++%visible]=i;
    }
    if(begin&&row<visible)return top(s,pos,height);
    return row>visible?history[row%visible]:begin;
  }
  // Keeps up to a third of the screen below the cursor, so a paragraph can be read.
  size_t view(const std::string& s,size_t pos,int height){
    size_t row=cachedTop(s,pos,height);
    for(size_t end;(end=next(s,row))<=pos;)row=end;
    for(int i=height/stride/3;i;i--){
      size_t end=next(s,row);
      if(end>s.size())break;
      row=end;
    }
    return cachedTop(s,row,height);
  }
  size_t top(const std::string& s,size_t pos,int height=232) const {
    size_t history[16]{},row=0;
    size_t visible=height/stride;
    for(size_t i=0;i<=pos;i=next(s,i))history[row++%visible]=i;
    return row>visible?history[row%visible]:0;
  }
  size_t vertical(const std::string& s,size_t pos,bool up,int* column=nullptr) const {
    size_t start=near(pos),prev=start,end=next(s,start);
    while(end<=pos){prev=start;start=end;end=next(s,start);}
    if((up&&!start)||(!up&&end>s.size()))return pos;
    int x=0;
    for(size_t i=start;i<pos;){auto g=glyph(s,i);x+=g.pixels;i=g.end;}
    // Keep the column when passing through shorter lines.
    if(column){if(*column<0)*column=x;else x=*column;}
    size_t dest=up?prev:end,limit=next(s,dest)-1;
    while(dest<limit){
      auto g=glyph(s,dest);
      if(g.end>limit||x<g.pixels)break;
      x-=g.pixels;
      dest=g.end;
    }
    return dest;
  }
};
