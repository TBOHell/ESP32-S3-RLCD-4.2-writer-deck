#include <cassert>
#include <cstring>
#include <map>
#include "../Deck/editor.h"
Editor editor;
#define FILE_WRITE true
std::map<std::string,std::string> files;
bool shortWrite=false;
struct File{
  std::string* bytes;
  size_t pos=0;
  operator bool(){return bytes;}
  bool isDirectory(){return false;}
  size_t size(){return bytes->size();}
  size_t write(const uint8_t* data,size_t n){
    if(shortWrite && n)n--;
    bytes->assign((const char*)data,n);
    return n;
  }
  size_t read(uint8_t* dst,size_t n){
    auto len=bytes->copy((char*)dst,n,pos);
    pos+=len;
    return len;
  }
  void flush(){}
  void close(){}
};
struct Card{
  bool setPins(int,int,int){return true;}
  bool begin(const char*,bool,bool){return true;}
  bool mkdir(const char*){return true;}
  bool exists(const char* p){return files.count(p);}
  bool remove(const char* p){return files.erase(p);}
  bool rename(const char* a,const char* b){
    if(!exists(a)||exists(b))return false;
    files[b]=files[a];return remove(a);
  }
  File open(const char* p,bool write=false){
    if(write)files[p].clear();
    return {exists(p)?&files[p]:nullptr};
  }
} SD_MMC;
#include "../Deck/storage.h"
int main(){
  assert(loadDraft());
  editor.body="first\n";
  assert(saveDraft());
  editor.body.assign(65536,'a');
  shortWrite=true;
  assert(!saveDraft() && files[draft]=="first\n");
  shortWrite=false;
  assert(saveDraft() && files[backup]=="first\n");
  assert(loadDraft() && editor.pos==65536);
  files.erase(draft);
  assert(loadDraft() && editor.body=="first\n");
  files[draft]="invalid\t";
  assert(!loadDraft());
}
