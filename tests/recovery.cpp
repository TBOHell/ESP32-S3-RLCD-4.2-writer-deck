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

  // Crash leftover: missing draft, old backup and new temp; temp is archived before the next save.
  files={{backup,"old"},{temp,"new"}};
  assert(loadDraft()&&editor.body=="old"&&offerRecovery&&files[recovered]=="new"&&files[draft]=="old");
  editor.body="newer";
  assert(saveDraft());
  assert(files[draft]=="newer"&&files[backup]=="old"&&!files.count(temp));
  assert(files[recovered]=="new");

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
}
