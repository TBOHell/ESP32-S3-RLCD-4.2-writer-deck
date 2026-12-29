#pragma once
#include <cassert>
#include <cstring>
#include <map>
#include <strings.h>
#include "../Deck/editor.h"
Editor editor;
#define FILE_WRITE true
// Like FAT, names keep their capitals but are found without them.
struct NoCase{bool operator()(const std::string& a,const std::string& b)const{return strcasecmp(a.c_str(),b.c_str())<0;}};
typedef std::map<std::string,std::string,NoCase> Files;
Files files;
Files folders; // Only the names matter.
bool shortWrite=false,corrupt=false;
int failAt=0,step=0;
bool fail(){return ++step==failAt;}
struct File{
  std::string* bytes;
  size_t pos=0;
  bool directory=false;
  std::string last{};
  operator bool(){return bytes||directory;}
  bool isDirectory(){return directory;}
  std::string getNextFileName(bool* isDir){
    auto f=files.upper_bound(last),d=folders.upper_bound(last);
    if(f==files.end()&&d==folders.end())return "";
    *isDir=f==files.end()||(d!=folders.end()&&NoCase()(d->first,f->first));
    return last=*isDir?d->first:f->first;
  }
  size_t size(){return bytes->size();}
  size_t write(const uint8_t* data,size_t n){
    if(fail())return 0;
    if(shortWrite && n)n--;
    bytes->assign((const char*)data,n);
    return n;
  }
  size_t read(uint8_t* dst,size_t n){
    if(fail())return 0;
    auto len=bytes->copy((char*)dst,n,pos);
    if(corrupt && len)dst[0]^=1;
    pos+=len;
    return len;
  }
  void flush(){}
  void close(){}
};
struct Card{
  bool inserted=true,mounted=true;
  bool setPins(int,int,int){return true;}
  bool begin(const char*,bool,bool){return mounted=inserted;}
  void end(){mounted=false;}
  bool mkdir(const char*){return true;}
  bool exists(const char* p){return mounted&&(!strcasecmp(p,"/DECK")||files.count(p)||folders.count(p));}
  bool remove(const char* p){return !fail()&&files.erase(p);}
  bool rename(const char* a,const char* b){
    if(!mounted||fail()||!files.count(a)||(strcasecmp(a,b)&&exists(b)))return false;
    std::string data=files[a];
    files.erase(a);
    files[b]=data;
    return true;
  }
  File open(const char* p,bool write=false){
    if(!mounted||fail())return {nullptr};
    if(!strcasecmp(p,"/DECK")||folders.count(p))return {nullptr,0,true};
    if(write)files[p].clear();
    return {exists(p)?&files[p]:nullptr};
  }
} SD_MMC;
#include "../Deck/storage.h"
bool saveDraft(){
  std::string encoded;
  encodeDraft(encoded);
  return commitDraft(encoded);
}
