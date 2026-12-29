#pragma once
#include <algorithm>
#include "utf8.h"
struct Editor {
  std::string body;
  size_t pos=0,changeAt=0;
  bool caps=false,limit=false;
  int words=0;
  static int runs(utf8::Text s,bool left,bool right){
    int n=0;
    for(size_t i=0;i<s.size();){
      bool inside=!utf8::space(utf8::take(s,i));
      n+=inside&&!left;
      left=inside;
    }
    return n+int(right&&!left);
  }
  void recount(){words=runs(body,false,false);}
  bool replace(size_t at,size_t end,utf8::Text text){
    limit=body.size()-(end-at)+text.size()>65536;
    if(limit)return false;
    size_t i=utf8::prior(body,at),j=end;
    bool left=at&&!utf8::space(utf8::take(body,i));
    bool right=end<body.size()&&!utf8::space(utf8::take(body,j));
    words+=runs(text,left,right)-runs(utf8::Text(body).substr(at,end-at),left,right);
    changeAt=at;
    if(text.empty())body.erase(at,end-at);
    else body.replace(at,end-at,text.data(),text.size());
    pos=utf8::snap(body,at+text.size());
    return true;
  }
  bool insert(uint32_t cp){
    return utf8::printable(cp)&&replace(pos,pos,utf8::encode(cp));
  }
  // The start of this paragraph, or the one before it. Down goes to the next one.
  size_t paragraph(bool up)const{
    if(!up){
      size_t i=body.find('\n',pos);
      return std::min(body.size(),body.find_first_not_of('\n',i));
    }
    size_t i=pos;
    while(i&&body[i-1]=='\n')--i;
    while(i&&body[i-1]!='\n')--i;
    return i;
  }
  bool key(int k,int m){
    limit=false;
    bool shift=m&0x22;
    if((m&0xdd)==0x40){
      // Right Alt on a US keyboard. No automatic changes to literal punctuation.
      if(k==45)return insert(shift?0x2013:0x2014);
      if(k==55)return insert(0x2026);
      if(k==47||k==48)return insert((shift?0x2018:0x201c)+(k-47));
      if(k==52)return insert(0x2019);
      if(k>=4&&k<=29){
        uint32_t cp=utf8::compose(((shift!=caps)?'A':'a')+k-4,0x301);
        return cp&&insert(cp);
      }
    }
    if(m&0xdd)return false;
    char c=0;
    if(k>=4&&k<=29)c=((shift!=caps)?'A':'a')+k-4;
    if(k>=30&&k<=39)c=(shift?"!@#$%^&*()":"1234567890")[k-30];
    if(k>=44&&k<=56)c=(shift?" _+{}||:\"~<>?":" -=[]\\\\;'\x60,./")[k-44];
    if(k==40)c='\n';
    if(k==43)c='\t';
    if(k==57)caps=!caps;
    if(k==75||k==78)pos=paragraph(k==75);
    if(k==80&&pos)pos=utf8::previous(body,pos);
    if(k==79&&pos<body.size())pos=utf8::next(body,pos);
    if(k==42&&pos)return replace(utf8::previous(body,pos),pos,{});
    if(k==76&&pos<body.size())return replace(pos,utf8::next(body,pos),{});
    return c&&insert(c);
  }
};
