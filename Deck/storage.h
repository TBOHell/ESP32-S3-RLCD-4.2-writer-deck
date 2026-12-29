#pragma once
const char *draft="/DECK/DRAFT.TXT", *temp="/DECK/NEW.TMP", *backup="/DECK/OLD.BAK";
const char* storageError="SD mount failed";
bool loadDraft(){
  if(!SD_MMC.setPins(38,21,39)||!SD_MMC.begin("/sdcard",true,false))return false;
  storageError="DECK folder or recovery error";
  if(!SD_MMC.exists("/DECK")&&!SD_MMC.mkdir("/DECK"))return false;
  if(!SD_MMC.exists(draft)&&SD_MMC.exists(backup)&&!SD_MMC.rename(backup,draft))return false;
  if(!SD_MMC.exists(draft)){
    if(SD_MMC.exists(temp))return false;
    editor=Editor{};
    return true;
  }
  storageError="Check draft format or size";
  File f=SD_MMC.open(draft);
  if(!f||f.isDirectory())return false;
  const size_t size=f.size();
  if(size>65536)return false;
  std::string data(size,' ');
  if(data.size()&&f.read((uint8_t*)data.data(),data.size())!=data.size())return false;
  for(unsigned char c:data)if(c!='\n'&&(c<32||c>126))return false;
  editor.body.swap(data);
  editor.pos=editor.body.size();
  return true;
}
bool saveDraft(){
  File f=SD_MMC.open(temp,FILE_WRITE);
  if(!f)return false;
  size_t n=editor.body.size();
  if(n&&f.write((const uint8_t*)editor.body.data(),n)!=n)return false;
  f.flush();
  f.close();
  File check=SD_MMC.open(temp);
  if(!check||check.size()!=n)return false;
  char buf[512];
  for(size_t i=0;i<n;i+=sizeof buf){
    size_t len=std::min(sizeof buf,n-i);
    if(check.read((uint8_t*)buf,len)!=len||memcmp(buf,editor.body.data()+i,len))return false;
  }
  check.close();
  if(SD_MMC.exists(draft)){
    if(SD_MMC.exists(backup)&&!SD_MMC.remove(backup))return false;
    if(!SD_MMC.rename(draft,backup))return false;
  }
  return SD_MMC.rename(temp,draft);
}
