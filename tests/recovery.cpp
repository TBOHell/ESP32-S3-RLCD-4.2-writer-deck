#include "mock_card.h"


int main(){
  // Failed backup recovery: rename error leaves backup and editor intact, retry succeeds.
  files={{backup,"recovered"}};
  editor.body="keep";
  step=0;failAt=1;
  assert(!loadDraft());
  assert(std::strcmp(storageError,"DECK folder or recovery error")==0);
  assert(files[backup]=="recovered"&&!files.count(draft)&&editor.body=="keep");
  failAt=0;
  assert(loadDraft()&&editor.body=="recovered"&&editor.pos==9u);
  assert(files[draft]=="recovered"&&!files.count(backup));

  // Recovered backup with invalid format is consumed as draft but rejected; editor unchanged.
  files={{backup,"bad\x01"}};
  editor.body="keep";
  assert(!loadDraft());
  assert(std::strcmp(storageError,"Check draft format or size")==0);
  assert(files[draft]=="bad\x01"&&!files.count(backup)&&editor.body=="keep");

  // Crash leftover: missing draft, old backup and new temp; the question returns until it is answered.
  files={{backup,"old"},{temp,"new"}};
  const char *rec1="/DECK/REC001.TXT",*rec2="/DECK/REC002.TXT",*rec3="/DECK/REC003.TXT";
  for(int boot=0;boot<3;boot++)
    assert(loadDraft()&&editor.body=="old"&&offerRecovery&&recoveredSize==3&&files[temp]=="new"&&files[draft]=="old");
  assert(keepDraft()&&editor.body=="old"&&files[rec1]=="new"&&!files.count(temp));
  assert(loadDraft()&&!offerRecovery);
  // The copy becomes the draft only if it can be read and kept. Otherwise nothing changes.
  files={{draft,"a\r\n"},{temp,"copy\n"},{rec1,"earlier"}};
  assert(loadDraft()&&offerRecovery&&crlf);
  for(int stop:{1,2,3}){
    step=0;failAt=stop;
    assert(!useCopy()&&editor.body=="a\n"&&crlf&&files[temp]=="copy\n"&&files[rec1]=="earlier");
  }
  failAt=0;
  assert(useCopy()&&editor.body=="copy\n"&&!crlf&&files[rec2]=="copy\n"&&!files.count(temp));
  files={{draft,"old"},{temp,"bad\x01"}};
  assert(loadDraft()&&!useCopy()&&editor.body=="old"&&files[temp]=="bad\x01"&&keepDraft());
  // A card pulled out at the prompt works again once it is back.
  files={{draft,"old"},{temp,"new"}};
  assert(loadDraft());
  SD_MMC.mounted=SD_MMC.inserted=false;
  assert(!useCopy()&&!remount()&&editor.body=="old");
  SD_MMC.inserted=true;
  assert(!useCopy()&&remount()&&useCopy()&&editor.body=="new"&&files[rec1]=="new");

  files={{draft,"old"},{backup,"older"}};
  assert(loadDraft());
  editor.body="newer";
  assert(saveDraft());
  assert(files[draft]=="newer"&&files[backup]=="old"&&!files.count(temp));

  // Corrupt read during load that produces a non-printable byte is rejected cleanly.
  files={{draft,"\n"}};
  editor.body="keep";
  corrupt=true;
  assert(!loadDraft());
  corrupt=false;
  assert(std::strcmp(storageError,"Check draft format or size")==0&&editor.body=="keep");

  // Backup rotation and recovery by retrying a save that failed at the final rename.
  files={{draft,"v1"}};
  editor.body="v2";
  assert(saveDraft()&&files[draft]=="v2"&&files[backup]=="v1");
  editor.body="v3";
  assert(saveDraft()&&files[draft]=="v3"&&files[backup]=="v2");
  editor.body="v4";
  step=0;failAt=7;
  assert(!saveDraft());
  assert(!files.count(draft)&&files[backup]=="v3"&&files[temp]=="v4");
  step=0;failAt=0;
  assert(saveDraft());
  assert(files[draft]=="v4"&&files[backup]=="v3"&&!files.count(temp));
  assert(loadDraft()&&editor.body=="v4"&&editor.pos==2u);

  // Card pulled out while writing: saves fail and keep the text, then work once it is back.
  SD_MMC.mounted=SD_MMC.inserted=false;
  assert(!commitOrRemount("v5")&&!commitOrRemount("v5"));
  assert(files[draft]=="v4"&&editor.body=="v4");
  SD_MMC.inserted=true;
  assert(!commitDraft("v5")); // The old mount stays dead without a remount.
  assert(commitOrRemount("v5")&&files[draft]=="v5"&&files[backup]=="v4"&&!files.count(temp));
  assert(!files.count(rec1));

  // A different card keeps its own files. A blank one just takes the draft.
  auto swap=[&](std::map<std::string,std::string> card){
    files={{draft,"mine"}};
    assert(loadDraft());
    files=card;
    SD_MMC.mounted=false;
  };
  swap({{draft,"theirs"},{backup,"older"},{temp,"part"}});
  assert(commitOrRemount("mine 2")&&files[draft]=="mine 2"&&!files.count(backup));
  assert(files[rec1]=="theirs"&&files[rec2]=="older"&&files[rec3]=="part");
  assert(commitOrRemount("mine 3")&&files[backup]=="mine 2"&&files[rec1]=="theirs");
  swap({});
  assert(commitOrRemount("mine 2")&&files.size()==1&&files[draft]=="mine 2");
  // Failing at any point while setting files aside loses nothing.
  for(int stop=1;;stop++){
    swap({{draft,"theirs"},{backup,"older"}});
    step=0;failAt=stop;
    bool ok=commitOrRemount("mine 2");
    bool done=stop>step;
    failAt=0;
    assert(ok||commitOrRemount("mine 2"));
    int theirs=0,older=0;
    for(auto& f:files){theirs+=f.second=="theirs";older+=f.second=="older";}
    assert(files[draft]=="mine 2"&&theirs==1&&older==1);
    if(done)break;
    assert(stop<50);
  }
  // The same card is recognised after any interrupted save.
  for(int stop=1;;stop++){
    files={{draft,"mine"},{backup,"older"}};
    assert(loadDraft());
    step=0;failAt=stop;
    bool ok=commitDraft("mine 2");
    failAt=0;
    SD_MMC.mounted=false;
    assert(commitOrRemount("mine 3")&&files[draft]=="mine 3"&&!files.count(rec1));
    if(ok)break;
  }
}
