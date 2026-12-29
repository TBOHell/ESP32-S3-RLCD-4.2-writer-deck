#pragma once
#include <cstdio>
#include <cstring>
#include <string>
#include <string_view>
const char *draft="/DECK/DRAFT.TXT", *temp="/DECK/NEW.TMP", *backup="/DECK/OLD.BAK";
const char* storageError="SD mount failed";
bool crlf=false,bom=false;
char recovered[24]{};
size_t recoveredSize=0;
bool offerRecovery=false;

// Archive interrupted writes before anything can open NEW.TMP for truncation.
// Even a plausible UTF-8 file might be a partial write.
bool preserveTemp(){
  if(!SD_MMC.exists(temp))return true;
  char path[24];
  for(int i=1;i<=999;i++){
    snprintf(path,sizeof path,"/DECK/REC%03d.TXT",i);
    if(SD_MMC.exists(path))continue;
    if(!SD_MMC.rename(temp,path))return false;
    strcpy(recovered,path);
    File f=SD_MMC.open(path);
    recoveredSize=f?f.size():0;
    offerRecovery=true;
    return true;
  }
  return false;
}

bool readText(const char* path){
  storageError="Cannot read draft";
  File f=SD_MMC.open(path);
  if(!f||f.isDirectory())return false;
  size_t n=f.size();
  storageError="Draft exceeds 64 KiB";
  if(n>131075)return false;
  std::string data;
  data.reserve(65539);
  bool windows=false,lf=false,afterCR=false;
  char chunk[512];
  while(n){
    size_t len=std::min(n,sizeof chunk);
    storageError="Card read failed";
    if(f.read((uint8_t*)chunk,len)!=len)return false;
    n-=len;
    storageError="Check draft format or size";
    for(size_t i=0;i<len;i++){
      unsigned char c=chunk[i];
      if(afterCR&&c!='\n')return false;
      if(c=='\r'){afterCR=true;continue;}
      if(c=='\n'){
        if(afterCR)windows=true;else lf=true;
        afterCR=false;
      }
      if(data.size()==65539|| (lf&&windows))return false;
      data.push_back(c);
    }
  }
  if(afterCR)return false;
  bool prefix=data.compare(0,3,"\xef\xbb\xbf")==0;
  if(prefix)data.erase(0,3);
  if(data.size()>65536||!utf8::valid(data))return false;
  bom=prefix;
  crlf=windows;
  editor.body.swap(data);
  editor.pos=editor.body.size();
  editor.limit=false;
  editor.recount();
  return true;
}

bool mountCard(){
  storageError="SD mount failed";
  if(!SD_MMC.setPins(38,21,39)||!SD_MMC.begin("/sdcard",true,false))return false;
  storageError="DECK folder or recovery error";
  return SD_MMC.exists("/DECK")||SD_MMC.mkdir("/DECK");
}

bool loadDraft(){
  recovered[0]=0;
  offerRecovery=false;
  if(!mountCard()||!preserveTemp())return false;
  if(!SD_MMC.exists(draft)&&SD_MMC.exists(backup)&&!SD_MMC.rename(backup,draft))return false;
  if(SD_MMC.exists(draft))return readText(draft);
  crlf=bom=false;
  editor=Editor{};
  return true;
}

// Write and verify exactly the same immutable bytes, including newline style.
bool commitDraft(std::string_view data){
  File f=SD_MMC.open(temp,FILE_WRITE);
  if(!f)return false;
  size_t n=data.size();
  if(n&&f.write((const uint8_t*)data.data(),n)!=n)return false;
  f.flush();
  f.close();
  File check=SD_MMC.open(temp);
  if(!check||check.size()!=n)return false;
  char buf[512];
  for(size_t i=0;i<n;i+=sizeof buf){
    size_t len=std::min(sizeof buf,n-i);
    if(check.read((uint8_t*)buf,len)!=len||memcmp(buf,data.data()+i,len))return false;
  }
  check.close();
  if(SD_MMC.exists(draft)){
    if(SD_MMC.exists(backup)&&!SD_MMC.remove(backup))return false;
    if(!SD_MMC.rename(draft,backup))return false;
  }
  return SD_MMC.rename(temp,draft);
}
// A card that was pulled out and put back needs a fresh mount before it works.
bool commitOrRemount(std::string_view data){
  if(commitDraft(data))return true;
  SD_MMC.end();
  return mountCard()&&commitDraft(data);
}

void encodeDraft(std::string& out){
  out.clear();
  if(bom)out.append("\xef\xbb\xbf");
  if(!crlf){out+=editor.body;return;}
  for(char c:editor.body){
    if(c=='\n')out.push_back('\r');
    out.push_back(c);
  }
}
