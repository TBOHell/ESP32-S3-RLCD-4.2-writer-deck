#pragma once
bool focusMode=false;
// Rows after the six cycling settings.
enum {Appearance=6,Keyboards,Shortcuts,Rows};
bool menuKey(int k){
  if(k==59){ // F2 closes any overlay and returns to the draft.
    focusMode=page!=0 || !focusMode;
    page=returnPage=0;
    return true;
  }
  if(k==58){
    if(page==3)page=returnPage;
    else{returnPage=page;page=3;}
    return true;
  }
  if(page==3){if(k==41||k==40||k==80)page=returnPage;return true;}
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
