#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <strings.h>
#include <string_view>
// The open text and its two companions. Each text has its own, so an interrupted
// save is always matched with the text it belongs to.
struct TextPaths{
  std::string text,temp,backup;
  explicit TextPaths(const std::string& name):text("/DECK/"+name){
    bool first=!strcasecmp(name.c_str(),"DRAFT.TXT");
    temp=first?"/DECK/NEW.TMP":text+".TMP";
    backup=first?"/DECK/OLD.BAK":text+".BAK";
  }
  bool used()const{
    return SD_MMC.exists(text.c_str())||SD_MMC.exists(temp.c_str())||SD_MMC.exists(backup.c_str());
  }
};
TextPaths paths("DRAFT.TXT");
const char *draft=paths.text.c_str(),*temp=paths.temp.c_str(),*backup=paths.backup.c_str();
void useText(const std::string& name){
  paths=TextPaths(name);
  draft=paths.text.c_str();temp=paths.temp.c_str();backup=paths.backup.c_str();
}
std::string openName(){return paths.text.substr(6);}
const char* storageError="SD mount failed";
bool crlf=false,bom=false;
size_t recoveredSize=0;
bool offerRecovery=false;

// The first unused name such as REC001.TXT, or nothing after 999.
std::string freeName(const char* prefix){
  char name[16];
  for(int i=1;i<=999;i++){
    snprintf(name,sizeof name,"%s%03d.TXT",prefix,i);
    if(!TextPaths(name).used())return name;
  }
  return {};
}
bool archive(const char* from){
  std::string name=freeName("REC");
  return !name.empty()&&SD_MMC.rename(from,("/DECK/"+name).c_str());
}

// Identifies the last draft read from or written to the card. 0 means none.
uint64_t known=0;
uint64_t fingerprint(std::string_view s,uint64_t h=14695981039346656037ull){
  for(unsigned char c:s)h=(h^c)*1099511628211ull;
  return h;
}
bool fingerprintFile(const char* path,uint64_t& h){
  File f=SD_MMC.open(path);
  if(!f||f.isDirectory())return false;
  char buf[512];
  h=fingerprint({});
  for(size_t n=f.size();n;){
    size_t len=std::min(n,sizeof buf);
    if(f.read((uint8_t*)buf,len)!=len)return false;
    h=fingerprint({buf,len},h);
    n-=len;
  }
  return true;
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
  editor.mark=Editor::none;
  editor.limit=false;
  editor.recount();
  return true;
}

// The card keeps what was cut or copied, so it outlasts switching off.
// One attempt each time: a failing card must not hold up the keyboard.
const char* const clipFile="/DECK/CLIPBOARD";
void keepClipboard(){
  if(!Editor::clipped)return;
  Editor::clipped=false;
  File f=SD_MMC.open(clipFile,FILE_WRITE);
  if(f)f.write((const uint8_t*)Editor::clipboard.data(),Editor::clipboard.size());
  f.close();
}
void restoreClipboard(){
  if(!SD_MMC.exists(clipFile))return;
  File f=SD_MMC.open(clipFile);
  if(!f||f.size()>65536)return;
  std::string data(f.size(),0);
  if(f.read((uint8_t*)&data[0],data.size())==data.size()&&utf8::valid(data))Editor::clipboard.swap(data);
}

bool mountCard(){
  storageError="SD mount failed";
  if(!SD_MMC.setPins(38,21,39)||!SD_MMC.begin("/sdcard",true,false))return false;
  storageError="DECK folder or recovery error";
  return SD_MMC.exists("/DECK")||SD_MMC.mkdir("/DECK");
}

// The interrupted copy stays in place until the prompt is answered, so a restart asks again.
// Even a plausible UTF-8 file might be a partial write.
bool loadText(){
  known=0;
  offerRecovery=false;
  if(SD_MMC.exists(temp)){
    File f=SD_MMC.open(temp);
    recoveredSize=f?f.size():0;
    offerRecovery=true;
  }
  if(!SD_MMC.exists(draft)&&SD_MMC.exists(backup)&&!SD_MMC.rename(backup,draft))return false;
  storageError="Cannot read draft";
  // readText comes last because it replaces the text in the editor.
  if(SD_MMC.exists(draft))return fingerprintFile(draft,known)&&readText(draft);
  crlf=bom=false;
  editor=Editor{};
  return true;
}
// Opens the last text. If this card does not have it, opens DRAFT.TXT.
bool loadDraft(){
  if(!mountCard())return false;
  if(!paths.used())useText("DRAFT.TXT");
  return loadText();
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
  if(!SD_MMC.rename(temp,draft))return false;
  known=fingerprint(data);
  return true;
}
// A card that was pulled out and put back needs a fresh mount before it works.
// If it holds some other draft, set its files aside instead of replacing them.
bool remount(uint64_t pending=0){
  SD_MMC.end();
  if(!mountCard())return false;
  uint64_t found=0;
  const char* newest=SD_MMC.exists(draft)?draft:SD_MMC.exists(backup)?backup:nullptr;
  bool ok=!newest||fingerprintFile(newest,found);
  if(ok&&found!=known&&(!found||found!=pending))
    for(auto path:{draft,backup,temp})ok=ok&&(!SD_MMC.exists(path)||archive(path));
  if(!ok)SD_MMC.end(); // The next save must come through here again.
  return ok;
}
bool commitOrRemount(std::string_view data){
  return commitDraft(data)||(remount(fingerprint(data))&&commitDraft(data));
}

// Answers to the recovery prompt. Both keep the interrupted copy as RECnnn.TXT.
bool keepDraft(){return SD_MMC.exists(temp)&&archive(temp);}
bool useCopy(){
  Editor before=editor;
  bool windows=crlf,prefix=bom;
  if(readText(temp)&&archive(temp))return true;
  editor=before;
  crlf=windows;
  bom=prefix;
  return false;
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
