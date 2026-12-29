#pragma once
// The texts in /DECK, one plain file each. Everything here runs only while the
// save worker is idle and the open text is on the card.
#include <algorithm>
#include <strings.h>
#include <vector>
struct TextFile{std::string name,preview;bool read=false;};
std::vector<TextFile> texts;

bool sameName(const std::string& a,const std::string& b){return !strcasecmp(a.c_str(),b.c_str());}
bool isText(const std::string& name){
  return name.size()>4&&name.size()<240&&name[0]!='.'&&sameName(name.substr(name.size()-4),".txt");
}
std::string title(const std::string& name){return isText(name)?name.substr(0,name.size()-4):name;}
// DRAFT.TXT and TEXTnnn.TXT are the names the deck gives by itself.
bool unnamed(const std::string& name){
  return sameName(name,"DRAFT.TXT")||(name.size()==11&&sameName(name.substr(0,4),"TEXT")&&
    name.find_first_not_of("0123456789",4)==7);
}
bool readNames(){
  texts.clear();
  File dir=SD_MMC.open("/DECK");
  if(!dir||!dir.isDirectory())return false;
  bool current=!known; // An unsaved text is not on the card yet.
  for(;;){
    bool folder=false;
    auto path=dir.getNextFileName(&folder);
    std::string name=path.c_str();
    if(name.empty())break;
    name.erase(0,name.rfind('/')+1);
    if(folder||!isText(name))continue;
    current|=sameName(name,openName());
    texts.push_back({name,{}});
  }
  std::sort(texts.begin(),texts.end(),[](const TextFile& a,const TextFile& b){
    return strcasecmp(a.name.c_str(),b.name.c_str())<0;
  });
  return current; // If the open text is missing, the card was pulled or changed.
}
bool listTexts(){return readNames()||(remount()&&(readNames()||!texts.empty()));}

// The opening words, read once for each row that is shown.
const std::string& preview(TextFile& t){
  if(t.read)return t.preview;
  t.read=true;
  File f=SD_MMC.open(("/DECK/"+t.name).c_str());
  char buf[160];
  size_t n=f&&!f.isDirectory()?f.read((uint8_t*)buf,std::min(f.size(),sizeof buf)):0;
  if(n>sizeof buf)n=0;
  utf8::Text s(buf,n);
  if(s.substr(0,3)=="\xef\xbb\xbf")s.remove_prefix(3);
  for(size_t i=0;i<s.size();){
    size_t at=i;
    uint32_t cp=utf8::take(s,i);
    if(cp==utf8::invalid)break; // Usually a letter cut in half by the buffer.
    if(!utf8::space(cp))t.preview.append(s.substr(at,i-at));
    else if(!t.preview.empty()&&t.preview.back()!=' ')t.preview+=' ';
  }
  return t.preview;
}

// An empty name starts a new text. On failure the open text stays as it was.
bool openText(std::string name){
  if(!SD_MMC.exists("/DECK"))return false;
  bool fresh=name.empty();
  if(fresh)name=freeName("TEXT");
  if(name.empty())return false;
  const std::string before=openName();
  const uint64_t was=known;
  useText(name);
  if((fresh||SD_MMC.exists(draft))&&loadText())return true;
  useText(before);
  known=was;
  offerRecovery=false;
  return false;
}

// What was typed, made safe as a file name. Empty means no name.
std::string cleanName(std::string s){
  if(s.size()>4&&sameName(s.substr(s.size()-4),".txt"))s.resize(s.size()-4);
  s.erase(0,std::min(s.size(),s.find_first_not_of(" .")));
  s.erase(s.find_last_not_of(" .")+1);
  return s.empty()?s:s+".txt";
}
bool nameAllowed(const std::string& s){
  if(s.find_first_of("\\/:*?\"<>|\n\t")!=std::string::npos)return false;
  for(size_t i=0;i<s.size();){
    uint32_t cp=utf8::take(s,i);
    if(cp==0x2028||cp==0x2029)return false;
  }
  return true;
}
// Deletes a text with its backup and interrupted copy. The text goes last, so a
// failure leaves it in the list. Deleting the open text leaves an empty new one.
bool deleteText(const std::string& name){
  const TextPaths p(name);
  if(!SD_MMC.exists(p.text.c_str()))return false;
  for(auto path:{&p.backup,&p.temp,&p.text})
    if(SD_MMC.exists(path->c_str())&&!SD_MMC.remove(path->c_str()))return false;
  if(sameName(name,openName())){
    std::string fresh=freeName("TEXT");
    if(!fresh.empty())useText(fresh);
    editor=Editor{};
    crlf=bom=offerRecovery=false;
    known=0;
  }
  return true;
}
enum class Rename{Done,Taken,Failed};
Rename renameText(const std::string& from,const std::string& to){
  const TextPaths a(from),b(to);
  const bool current=sameName(from,openName());
  if(!SD_MMC.exists(a.text.c_str()))return Rename::Failed;
  if(sameName(from,to)){
    // Only capitals differ. The card finds the companions either way.
    if(from!=to&&!SD_MMC.rename(a.text.c_str(),b.text.c_str()))return Rename::Failed;
  }else{
    if(b.used())return Rename::Taken;
    // The text moves last, so an interruption never leaves only its backup behind.
    const std::string *old[]={&a.backup,&a.temp,&a.text},*next[]={&b.backup,&b.temp,&b.text};
    bool moved[3]{};
    for(int i=0;i<3;i++){
      if(!SD_MMC.exists(old[i]->c_str()))continue;
      moved[i]=SD_MMC.rename(old[i]->c_str(),next[i]->c_str());
      if(moved[i])continue;
      while(i--)if(moved[i])SD_MMC.rename(next[i]->c_str(),old[i]->c_str());
      return Rename::Failed;
    }
  }
  if(current)useText(to);
  return Rename::Done;
}
