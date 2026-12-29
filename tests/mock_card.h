#pragma once
#include <cassert>
#include <cstring>
#include <map>
#include "../Deck/editor.h"
Editor editor;
#define FILE_WRITE true
std::map<std::string,std::string> files;
bool shortWrite=false,corrupt=false;
int failAt=0,step=0;
bool fail(){return ++step==failAt;}
struct File{
  std::string* bytes;
  size_t pos=0;
  operator bool(){return bytes;}
  bool isDirectory(){return false;}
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
  bool exists(const char* p){return files.count(p);}
  bool remove(const char* p){return !fail()&&files.erase(p);}
  bool rename(const char* a,const char* b){
    if(!mounted||fail()||!exists(a)||exists(b))return false;
    files[b]=files[a];return files.erase(a);
  }
  File open(const char* p,bool write=false){
    if(!mounted||fail())return {nullptr};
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
