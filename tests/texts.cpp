#include "mock_card.h"
#include "../Deck/texts.h"
std::string P(const char* n){return std::string("/DECK/")+n;}
void start(Files card,const char* open="DRAFT.TXT"){
  files=card;
  step=failAt=0;
  SD_MMC.inserted=SD_MMC.mounted=true;
  useText(open);
  assert(loadDraft());
}
int main(){
  // Names.
  assert(isText("a.txt")&&isText("A.TxT")&&!isText(".txt")&&!isText("._a.txt")&&!isText("a.TXT.BAK")&&!isText("NEW.TMP"));
  assert(title("My story.txt")=="My story"&&title("odd")=="odd");
  assert(unnamed("DRAFT.TXT")&&unnamed("text012.txt")&&!unnamed("TEXTILE.TXT")&&!unnamed("TEXT12.TXT")&&!unnamed("Story.txt"));
  assert(cleanName("  Story. ")=="Story.txt"&&cleanName("Story.TXT")=="Story.txt"&&cleanName("a.b")=="a.b.txt");
  assert(cleanName("").empty()&&cleanName(" . ").empty()&&cleanName("...hidden")=="hidden.txt");
  assert(cleanName(".txt")=="txt.txt");
  for(char c:std::string("\\/:*?\"<>|\n\t"))assert(!nameAllowed(std::string("a")+c));
  assert(nameAllowed("Caf\u00e9 \u2014 it\u2019s 1.")&&!nameAllowed("a\u2028"));

  // The list holds only texts, in order, whatever their capitals.
  folders={{P("Folder.txt"),""}};
  start({{P("DRAFT.TXT"),"d"},{P("DRAFT.TXT.BAK"),"x"},{P("OLD.BAK"),"x"},{P("beta.txt"),"b"},{P("Alpha.TXT"),"a"},{P("zeta.md"),"z"},{P("._beta.txt"),"m"}});
  assert(listTexts()&&texts.size()==3&&texts[0].name=="Alpha.TXT"&&texts[1].name=="beta.txt"&&texts[2].name=="DRAFT.TXT");
  folders.clear();

  // The opening words, on one line.
  files[P("beta.txt")]="\xef\xbb\xbf\r\n  Once\n\n upon\ta time ";
  assert(preview(texts[1])=="Once upon a time ");
  files[P("beta.txt")]="changed";
  assert(preview(texts[1])=="Once upon a time "); // Read once.
  files[P("Alpha.TXT")]=std::string(159,'a')+"\u00e9";
  assert(preview(texts[0])==std::string(159,'a')); // Never half a letter.
  TextFile gone{"gone.txt",{}};
  assert(preview(gone).empty());

  // Open another text and come back. Each keeps its own backup.
  start({{P("DRAFT.TXT"),"one"},{P("b.txt"),"two\r\n"}});
  assert(openText("b.txt")&&editor.body=="two\n"&&crlf&&openName()=="b.txt");
  editor.key(4,0);
  assert(saveDraft()&&files[P("b.txt")]=="two\r\na"&&files[P("b.txt.BAK")]=="two\r\n");
  assert(files[P("DRAFT.TXT")]=="one"&&!files.count(P("OLD.BAK"))&&files.size()==3);
  assert(openText("DRAFT.TXT")&&editor.body=="one"&&!crlf);

  // An interrupted save is offered only with the text it belongs to.
  files[P("b.txt.TMP")]="part";
  assert(loadDraft()&&!offerRecovery&&openText("b.txt")&&offerRecovery&&recoveredSize==4);
  assert(keepDraft()&&files[P("REC001.TXT")]=="part");

  // A new text takes the first free name and appears on the card with its first save.
  start({{P("DRAFT.TXT"),"one"},{P("TEXT001.TXT"),"x"},{P("TEXT002.TXT.BAK"),"y"}});
  assert(openText("")&&openName()=="TEXT003.TXT"&&editor.body.empty()&&!known&&files.size()==3);
  assert(listTexts()&&texts.size()==2);
  editor.body="new";
  assert(saveDraft()&&files[P("TEXT003.TXT")]=="new"&&files[P("DRAFT.TXT")]=="one");

  // A text that cannot be opened leaves the open one alone, wherever it fails.
  start({{P("DRAFT.TXT"),"one"},{P("bad.txt"),"\x01"},{P("b.txt"),"two"}});
  auto unchanged=[&]{return openName()=="DRAFT.TXT"&&editor.body=="one"&&known==fingerprint("one")&&!offerRecovery;};
  files[P("bad.txt.TMP")]="part";
  assert(!openText("bad.txt")&&unchanged()&&!openText("gone.txt")&&unchanged());
  for(int stop=1;;stop++){
    step=0;failAt=stop;
    bool ok=openText("b.txt");
    failAt=0;
    if(ok)break;
    assert(unchanged()&&stop<50);
  }
  editor.body+="!";
  assert(openText("DRAFT.TXT"));
  editor.body="one!";
  assert(saveDraft()&&files[P("DRAFT.TXT")]=="one!"&&files[P("b.txt")]=="two");

  // The deck starts with the last text, or the draft if this card does not have it.
  start({{P("DRAFT.TXT"),"one"},{P("b.txt"),"two"}},"b.txt");
  assert(editor.body=="two");
  start({{P("DRAFT.TXT"),"one"}},"b.txt");
  assert(editor.body=="one"&&openName()=="DRAFT.TXT");
  start({{P("b.txt.BAK"),"two"}},"b.txt");
  assert(editor.body=="two"&&files.count(P("b.txt")));

  // Renaming takes the companions along, and saving goes on under the new name.
  start({{P("DRAFT.TXT"),"one"},{P("OLD.BAK"),"old"},{P("b.txt"),"two"},{P("c.txt.BAK"),"c"}});
  assert(renameText("DRAFT.TXT","Story.txt")==Rename::Done&&openName()=="Story.txt");
  assert(files[P("Story.txt")]=="one"&&files[P("Story.txt.BAK")]=="old"&&files.size()==4);
  editor.body="one!";
  assert(saveDraft()&&files[P("Story.txt")]=="one!"&&files[P("Story.txt.BAK")]=="one"&&files.size()==4);
  assert(renameText("Story.txt","B.TXT")==Rename::Taken&&renameText("Story.txt","c.txt")==Rename::Taken);
  assert(openName()=="Story.txt"&&renameText("gone.txt","d.txt")==Rename::Failed);
  // Another text can be renamed too. The open one stays open.
  assert(renameText("b.txt","d.txt")==Rename::Done&&openName()=="Story.txt"&&files[P("d.txt")]=="two");
  // Changing only the capitals works.
  assert(renameText("Story.txt","STORY.txt")==Rename::Done&&openName()=="STORY.txt");
  assert(files.find(P("story.txt"))->first==P("STORY.txt")&&files[P("STORY.txt")]=="one!");
  assert(saveDraft()&&files[P("STORY.txt.BAK")]=="one!"&&loadDraft()&&editor.body=="one!");

  // A rename that fails at any step puts everything back.
  const Files card={{P("a.txt"),"text"},{P("a.txt.BAK"),"backup"},{P("a.txt.TMP"),"temp"}};
  for(int stop=1;;stop++){
    start(card,"a.txt");
    step=0;failAt=stop;
    auto result=renameText("a.txt","z.txt");
    failAt=0;
    if(result==Rename::Done){assert(stop==4&&files.size()==3&&files[P("z.txt")]=="text");break;}
    assert(result==Rename::Failed&&openName()=="a.txt"&&files==card);
  }

  // A card that was pulled out works again once it is back. Another card is left alone.
  start({{P("DRAFT.TXT"),"one"},{P("b.txt"),"two"}});
  SD_MMC.inserted=SD_MMC.mounted=false;
  assert(!listTexts()&&!openText("b.txt")&&!openText("")&&openName()=="DRAFT.TXT"&&editor.body=="one");
  assert(renameText("DRAFT.TXT","x.txt")==Rename::Failed);
  SD_MMC.inserted=true;
  assert(listTexts()&&texts.size()==2&&openText("b.txt")&&editor.body=="two");
  files={{P("other.txt"),"other"}};
  SD_MMC.mounted=false;
  assert(listTexts()&&texts.size()==1&&files.size()==1&&files[P("other.txt")]=="other");

  // Deleting takes the companions too and touches nothing else.
  const Files two={{P("a.txt"),"text"},{P("a.txt.BAK"),"backup"},{P("a.txt.TMP"),"temp"},{P("b.txt"),"two"},{P("b.txt.BAK"),"b"}};
  start(two,"b.txt");
  assert(deleteText("a.txt")&&files==(Files{{P("b.txt"),"two"},{P("b.txt.BAK"),"b"}}));
  assert(openName()=="b.txt"&&editor.body=="two"&&known==fingerprint("two"));
  assert(!deleteText("a.txt"));
  // Deleting the open text leaves an empty one that does not bring it back.
  start(two,"a.txt");
  assert(offerRecovery&&deleteText("a.txt")&&editor.body.empty()&&!known&&!offerRecovery);
  assert(openName()=="TEXT001.TXT"&&files.size()==2&&listTexts()&&texts.size()==1);
  editor.body="new";
  assert(saveDraft()&&files[P("TEXT001.TXT")]=="new"&&!files.count(P("a.txt")));
  // If any step fails, the text itself is still there and still open.
  for(int stop=1;;stop++){
    start(two,"a.txt");
    step=0;failAt=stop;
    bool ok=deleteText("a.txt");
    failAt=0;
    if(ok){assert(stop==4);break;}
    assert(files[P("a.txt")]=="text"&&files[P("b.txt")]=="two"&&openName()=="a.txt"&&editor.body=="text");
    assert(deleteText("a.txt"));
  }
  start(two,"b.txt");
  SD_MMC.mounted=false;
  assert(!deleteText("a.txt")&&files==two);
}
