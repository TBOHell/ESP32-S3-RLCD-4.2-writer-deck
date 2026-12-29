#pragma once
#include "layout.h"
Layout layout;
Preferences prefs;
int page=0,selection=0;
uint8_t settings[6]={0,1,0,0,1,1};
const int counts[]={2,3,2,2,2,3};
const int minutes[]={5,10,30};
const char* labels[]={"Typeface","Text size","Line spacing","Margins","Word count","Sleep after","Bluetooth keyboards"};
const char* values[][3]={{"Serif","Sans serif"},{"Small","Medium","Large"},{"Regular","Relaxed"},{"Standard","Wide"},{"Hidden","Shown"},{"5 minutes","10 minutes","30 minutes"}};
const uint8_t* fonts[][3]={{u8g2_font_ncenR10_tr,u8g2_font_ncenR12_tr,u8g2_font_ncenR14_tr},
  {u8g2_font_helvR10_tr,u8g2_font_helvR12_tr,u8g2_font_helvR14_tr}};
void setType(){
  screen->setFont(fonts[settings[0]][settings[1]]);
  for(int c=32;c<=126;c++)layout.width[c]=u8g2_GetGlyphWidth(screen->getU8g2(),c);
  layout.stride=19+settings[1]*4+settings[2]*5;
  layout.margin=settings[3]?40:14;
}
void initUI(){
  prefs.begin("writer",false);
  if(prefs.getBytesLength("style")==sizeof settings)prefs.getBytes("style",settings,sizeof settings);
  for(int i=0;i<6;i++)settings[i]%=counts[i];
  setType();
}
bool menuKey(int k){
  if(k==41){page=page==2?1:1-page;return true;}
  if(!page)return false;
  if(page==2){if(k==40||k==80)page=1;return true;}
  if(k==81)selection=(selection+1)%7;
  if(k==82)selection=(selection+6)%7;
  if(k==40||k==79||k==80){
    if(selection==6)page=2;
    else{
      int n=counts[selection];
      settings[selection]=(settings[selection]+(k==80?n-1:1))%n;
      prefs.putBytes("style",settings,sizeof settings);
      setType();
    }
  }
  return true;
}
void rightText(int x,int y,const char* text){
  screen->drawStr(x-screen->getStrWidth(text),y,text);
}
void drawMenu(){
  if(page==2){
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(15,55,"Saved Bluetooth devices");
    int n=prefs.getUChar("bonds",0);
    if(!n)screen->drawStr(15,92,"No saved keyboards yet.");
    for(int i=0;i<n&&i<6;i++){
      String name=prefs.getString(("peer"+String(i)).c_str(),"");
      screen->drawStr(15,86+30*i,name.c_str());
    }
    return;
  }
  for(int i=0;i<7;i++){
    int y=53+27*i;
    if(i==selection){screen->drawBox(9,y-18,382,25);screen->setDrawColor(0);}
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(20,y,labels[i]);
    rightText(378,y,i==6?">":values[i][settings[i]]);
    screen->setDrawColor(1);
  }
  screen->setFont(fonts[settings[0]][settings[1]]);
  screen->drawStr(layout.margin,258,"The day began quietly.");
}
void drawDraft(){
  screen->setFont(fonts[settings[0]][settings[1]]);
  size_t start=layout.top(editor.body,editor.pos);
  for(int line=0;line<232/layout.stride&&start<=editor.body.size();line++){
    int y=30+layout.stride*(line+1)-5,x=layout.margin;
    size_t end=layout.next(editor.body,start);
    for(size_t i=start;i<end;i++){
      if(i==editor.pos)screen->drawVLine(x-1,y-screen->getAscent(),screen->getAscent()+3);
      if(i==editor.body.size()||editor.body[i]=='\n')break;
      x+=screen->drawGlyph(x,y,editor.body[i]);
    }
    start=end;
  }
}
// Front view, USB on the right. V2 centers: (36.25 + 10*n - 1.5) * 400 / 84.8.
void buttonLabel(int x,const char* label){
  screen->drawTriangle(x,1,x-3,5,x+3,5);
  screen->drawStr(x-screen->getStrWidth(label)/2,21,label);
}
void draw(){
  screen->clearBuffer();
  screen->setFont(u8g2_font_helvB08_tr);
  buttonLabel(164,page?"Back":"Menu");
  buttonLabel(211,"Power");
  buttonLabel(258,selected?"Sleep":"Input");
  screen->setFont(u8g2_font_helvR08_tr);
  screen->drawStr(10,18,selected?connection:"Tap BLE / Hold USB");
  drawBattery();
  screen->drawHLine(12,27,376);
  if(page)drawMenu();
  else if(!mounted){
    screen->setFont(u8g2_font_helvR12_tr);
    screen->drawStr(42,144,"Insert a FAT32 card and restart.");
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(42,174,"Settings work without a card.");
  }else drawDraft();
  screen->drawHLine(12,270,376);
  screen->setFont(u8g2_font_helvR08_tr);
  char status[80];
  if(passkey)snprintf(status,sizeof status,"Type %06lu on keyboard + Enter",(unsigned long)passkey);
  else if(failed||dropped)strcpy(status,failed?"Save failed - Ctrl+S to retry":"Input overflow - check text");
  else if(page)strcpy(status,page==2?"Esc   Back":"Up / Down   Select      Left / Right   Change      Esc   Done");
  else if(!mounted)snprintf(status,sizeof status,"%s   /   Esc   Settings",storageError);
  else{
    int words=0;bool inside=false;
    for(char c:editor.body){bool letter=c>' ';words+=letter&&!inside;inside=letter;}
    String count=settings[4]?String(words)+" words     ":"";
    snprintf(status,sizeof status,"%s%s",count.c_str(),editor.body.size()==65536?"Full":dirty?"Unsaved":"Ready");
    rightText(385,289,"Ctrl+S   Save      Esc   Settings");
  }
  screen->drawStr(13,289,status);
  screen->sendBuffer();
}
