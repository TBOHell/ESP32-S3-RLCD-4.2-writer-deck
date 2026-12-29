#include "mock_card.h"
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
  files[draft]="invalid\x01";
  assert(!loadDraft());

  for(size_t n:{0,1,511,512,513,65536}){
    std::string next(n,'w');
    for(int stop=1;;stop++){
      files={{draft,"safe"},{backup,"older"}};
      editor.body=next;
      step=0;failAt=stop;
      bool ok=saveDraft();
      assert(ok==(stop>step));
      failAt=0;
      editor=Editor{};
      assert(loadDraft());
      assert(editor.body==(ok?next:"safe"));
      if(ok)break;
      assert(stop<150);
    }
  }
  files={{draft,"safe"}};
  editor.body="new";
  corrupt=true;
  assert(!saveDraft()&&files[draft]=="safe");
  corrupt=false;
  for(int byte=0;byte<256;byte++){
    files[draft]=std::string(1,char(byte));
    assert(loadDraft()==(byte==9||byte==10||(byte>=32&&byte<=126)));
  }
  files[draft]=std::string(65537,'x');
  assert(!loadDraft());
  files={{temp,"unfinished"}};
  assert(loadDraft()&&offerRecovery&&files[recovered]=="unfinished");
  files.clear();
  editor.body="previous session";
  assert(loadDraft()&&editor.body.empty()&&editor.pos==0);
}
