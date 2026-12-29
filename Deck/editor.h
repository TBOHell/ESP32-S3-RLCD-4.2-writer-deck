#pragma once
#include <string>
struct Editor {
  std::string body;
  size_t pos=0;
  bool caps=false;
  bool key(int k,int m){
    if(m&0xdd) return false;
    bool shift=m&0x22;
    char c=0;
    if(k>=4 && k<=29) c=((shift!=caps)?'A':'a')+k-4;
    if(k>=30 && k<=39) c=(shift?"!@#$%^&*()":"1234567890")[k-30];
    if(k>=44 && k<=56) c=(shift?" _+{}||:\"~<>?":" -=[]\\\\;'\x60,./")[k-44];
    if(k==40)c='\n';
    if(k==57)caps=!caps;
    if(k==80 && pos)--pos;
    if(k==79 && pos<body.size())++pos;
    if(k==42 && pos){body.erase(--pos,1);return true;}
    if(k==76 && pos<body.size()){body.erase(pos,1);return true;}
    if(c && body.size()<65536){body.insert(pos++,1,c);return true;}
    return false;
  }
};
