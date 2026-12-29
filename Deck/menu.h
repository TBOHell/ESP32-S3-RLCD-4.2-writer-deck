#pragma once
// Rows after the six cycling settings.
enum {Appearance=6,Keyboards,Shortcuts,Rows};
enum {TextsPage=4,NamePage,DeletePage};
const int textRows=10; // Rows on one screen of the list of texts.
int textRow=0,textCount=1; // Row 0 starts a new text.
bool listed=false; // The list matches the card.
bool chosen=false; // Enter was pressed on a row.
bool removing=false; // Enter was pressed to delete the row.
int nameReturn=0;
bool menuKey(int k){
  if(k==59){
    page=page==TextsPage?0:TextsPage;
    listed=chosen=removing=false;
    return true;
  }
  if(k==58){
    if(page==3)page=returnPage;
    else{returnPage=page;page=3;}
    return true;
  }
  if(page==3){if(k==41||k==40||k==80)page=returnPage;return true;}
  if(page==NamePage){if(k==41)page=nameReturn;return true;}
  if(page==DeletePage){
    if(k==41)page=TextsPage;
    if(k==40)removing=true;
    return true;
  }
  if(page==TextsPage){
    if(k==42&&listed&&textRow)page=DeletePage;
    if(k==41)page=0;
    if(k==40)chosen=listed;
    int step=k==81?1:k==82?-1:k==78?textRows:k==75?-textRows:0;
    textRow=std::max(0,std::min(textCount-1,textRow+step));
    return true;
  }
  if(k==41){page=page==2?1:1-page;return true;}
  if(!page)return false;
  if(page==2){if(k==40||k==80)page=1;return true;}
  if(k==81)selection=(selection+1)%Rows;
  if(k==82)selection=(selection+Rows-1)%Rows;
  if(k==40||k==79||k==80){
    if(selection==Shortcuts){returnPage=1;page=3;}
    else if(selection==Keyboards)page=2;
    else if(selection==Appearance){light=!light;prefs.putBool("light",light);}
    else{
      int n=counts[selection];
      settings[selection]=(settings[selection]+(k==80?n-1:1))%n;
      prefs.putBytes("style",settings,sizeof settings);
      setType();
    }
  }
  return true;
}
