#include "mock_card.h"
#include <random>
#include "../Deck/layout.h"
int main(){
  // Reboot after the verified write but before the last rename, then edit twice.
  files={{draft,"old text"},{"/DECK/REC001.TXT","keep"}};
  assert(loadDraft());
  editor.body="new text";
  step=0;failAt=6;
  assert(!saveDraft());
  failAt=0;
  assert(loadDraft()&&offerRecovery&&editor.body=="old text");
  std::string copy="/DECK/REC002.TXT";
  assert(files[temp]=="new text"&&keepDraft());
  assert(files[copy]=="new text"&&files["/DECK/REC001.TXT"]=="keep");
  editor.body+="!";
  assert(saveDraft()&&loadDraft()&&files[copy]=="new text");
  assert(readText(copy.c_str())&&editor.body=="new text");
  assert(saveDraft()&&loadDraft()&&files[backup]=="old text!");
  files={{draft,"old"},{temp,"pending"}};
  step=0;failAt=1;
  assert(loadDraft()&&offerRecovery);
  step=0;
  assert(!keepDraft()&&files[temp]=="pending"&&files[draft]=="old");
  failAt=0;
  files={{draft,std::string(511,'a')+"\r\nb\r\n"}};
  assert(loadDraft()&&crlf&&editor.words==2);
  editor.key(4,0);
  assert(saveDraft()&&files[draft]==std::string(511,'a')+"\r\nb\r\na");
  files[draft]="mixed\r\nline\n";
  assert(!loadDraft());
  files[draft]="";
  for(int i=0;i<65536;i++)files[draft]+="\r\n";
  assert(loadDraft()&&editor.body.size()==65536&&saveDraft());
  assert(files[draft].size()==131072);

  // Compare cached positioning and incremental counts against complete rescans.
  Layout cached;
  std::mt19937 rng(415);
  for(auto& w:cached.width)w=2+rng()%17;
  Layout full=cached;
  editor=Editor{};
  for(int i=0;i<60000;i++)editor.key(i%11?4:44,0);
  for(int i=0;i<2000;i++){
    if(i%59==0)editor.pos=rng()%(editor.body.size()+1);
    int codes[]={4,5,44,40,42,76,79,80};
    if(editor.key(codes[rng()%8],0))cached.invalidate(editor.pos?editor.pos-1:0);
    int expected=editor.words;
    editor.recount();
    assert(expected==editor.words);
    int height=i%2?232:284;
    assert(cached.cachedTop(editor.body,editor.pos,height)==full.top(editor.body,editor.pos,height));
    assert(cached.vertical(editor.body,editor.pos,i%2)==full.vertical(editor.body,editor.pos,i%2));
  }
}
