#pragma once
#include <string>
struct Editor {
  std::string body;
  size_t pos=0;
  bool caps=false;
  int words=0;
  void recount(){
    words=0;
    for(size_t i=0;i<body.size();i++)
      words+=body[i]>' '&&(!i||body[i-1]<=' ');
  }
  // Difference in word runs created by inserting c between two neighbors.
  int delta(size_t at,char c,bool removing)const{
    bool left=at&&body[at-1]>' ';
    size_t after=at+removing;
    bool right=after<body.size()&&body[after]>' ';
    return c>' '?int(!left&&!right):int(left&&right);
  }
  bool eraseAtCursor(){
    words-=delta(pos,body[pos],true);
    body.erase(pos,1);
    return true;
  }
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
    if(k==42 && pos){--pos;return eraseAtCursor();}
    if(k==76 && pos<body.size()){return eraseAtCursor();}
    if(c && body.size()<65536){words+=delta(pos,c,false);body.insert(pos++,1,c);return true;}
    return false;
  }
};
