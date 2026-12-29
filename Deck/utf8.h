#pragma once
#include <string>
#include <string_view>
#include <cstdint>

namespace utf8 {
using Text=std::string_view;
constexpr uint32_t invalid=0x110000;
inline bool continuation(unsigned char c){return (c&0xc0)==0x80;}
inline bool scalar(uint32_t c){return c<invalid&&!(c>=0xd800&&c<=0xdfff);}
inline bool printable(uint32_t c){
  return scalar(c)&&(c==9||c==10||(c>=32&&(c<127||c>159)));
}
inline uint32_t take(Text s,size_t& i){
  if(i>=s.size())return invalid;
  uint32_t b=(unsigned char)s[i++];
  if(b<128)return b;
  if(b<194||b>244)return invalid;
  int n=b<224?1:b<240?2:3;
  uint32_t value=b&(0x3f>>n);
  for(int j=0;j<n;j++){
    if(i>=s.size()||!continuation(s[i]))return invalid;
    value=(value<<6)|(s[i++]&63);
  }
  if((n==2&&value<2048)||(n==3&&value<65536)||!scalar(value))return invalid;
  return value;
}
inline std::string encode(uint32_t cp){
  if(!scalar(cp))return {};
  if(cp<128)return std::string(1,char(cp));
  int n=cp<2048?1:cp<65536?2:3;
  char bytes[4];
  for(int i=n;i;i--){bytes[i]=char(128|(cp&63));cp>>=6;}
  bytes[0]=char((n==1?192:n==2?224:240)|cp);
  return {bytes,size_t(n+1)};
}
inline bool valid(Text s){
  for(size_t i=0;i<s.size();)if(!printable(take(s,i)))return false;
  return true;
}
inline bool space(uint32_t c){
  return c<=32||c==160||c==0x1680||(c>=0x2000&&c<=0x200a)||
    c==0x2028||c==0x2029||c==0x202f||c==0x205f||c==0x3000;
}
inline size_t prior(Text s,size_t i){
  if(i)while(--i&&continuation(s[i])){}
  return i;
}
struct Range{uint32_t first,last;uint8_t flags;};
struct Accent{uint16_t base,mark,letter;};
#include "unicode_data.h"
inline uint32_t compose(uint32_t base,uint32_t mark){
  for(auto a:accents)if(a.base==base&&a.mark==mark)return a.letter;
  return 0;
}
enum Break {Other,Cr,Lf,Control,Extend,Join,Regional,Prepend,Spacing,
            Lead,Vowel,Tail,LV,LVT};
inline unsigned prop(uint32_t c){
  if(c>=32&&c<127)return Other;
  if(c>=0xac00&&c<=0xd7a3)return (c-0xac00)%28?LVT:LV;
  size_t a=0,b=sizeof ranges/sizeof *ranges;
  while(a<b){
    size_t m=(a+b)/2;
    if(c<ranges[m].first)b=m;
    else if(c>ranges[m].last)a=m+1;
    else return ranges[m].flags;
  }
  return Other;
}
// Unicode 17 extended grapheme clusters (UAX #29). Input starts on a boundary.
inline size_t next(Text s,size_t i){
  if(i>=s.size())return s.size();
  if((unsigned char)s[i]<128 && (i+1==s.size()||(unsigned char)s[i+1]<128)
     &&s[i]!='\r')return i+1;
  unsigned p=prop(take(s,i));
  bool pict=p&16,joined=false;
  int indic=(p&32)?1:0;
  int regional=(p&15)==Regional;
  while(i<s.size()){
    size_t end=i;
    unsigned f=prop(take(s,end)),a=p&15,b=f&15;
    bool attach;
    if(a==Cr&&b==Lf)attach=true;
    else if((a>=Cr&&a<=Control)||(b>=Cr&&b<=Control))attach=false;
    else attach=(a==Lead&&(b==Lead||b==Vowel||b==LV||b==LVT))||
      ((a==LV||a==Vowel)&&(b==Vowel||b==Tail))||
      ((a==LVT||a==Tail)&&b==Tail)||b==Extend||b==Join||b==Spacing||
      a==Prepend||(indic==2&&(f&32))||(joined&&(f&16))||
      (b==Regional&&regional%2);
    if(!attach)break;
    if(f&32)indic=1;
    else if((f&64)&&indic)indic=2;
    else if(!(f&128))indic=0;
    joined=b==Join&&pict;
    if(b!=Extend)pict=f&16;
    regional=b==Regional?regional+1:0;
    p=f;i=end;
  }
  return i;
}
// Restart segmentation at an unambiguous boundary before the requested position.
// Two ordinary scalars break even if earlier context contains a joiner or linker.
inline size_t previous(Text s,size_t pos){
  if(!pos)return 0;
  size_t i=prior(s,pos);
  while(i){
    size_t a=prior(s,i),b=i;
    const unsigned left=prop(take(s,a))&15,right=prop(take(s,b))&15;
    if((left==Other&&right==Other)||left==Lf||left==Control)break;
    i=prior(s,i);
  }
  while(i<pos){
    size_t end=next(s,i);
    if(end>=pos)break;
    i=end;
  }
  return i;
}
inline size_t snap(Text s,size_t pos){
  if(!pos||pos==s.size())return pos;
  if((unsigned char)s[pos-1]<128&&(unsigned char)s[pos]<128)return pos;
  return next(s,previous(s,pos));
}
}
