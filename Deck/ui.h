#pragma once
#include "layout.h"
Layout layout;
Preferences prefs;
int page=0,selection=0,returnPage=0;
bool light=false;
void present(){
  if(light){
    screen->setDrawColor(2);
    screen->drawBox(0,0,400,300);
    screen->setDrawColor(1);
  }
  screen->sendBuffer();
}
uint8_t settings[6]={0,1,0,0,1,1};
const int counts[]={2,3,2,2,2,3};
const int minutes[]={5,10,30};
const char* labels[]={"Typeface","Text size","Line spacing","Margins","Word count","Sleep after","Appearance","Bluetooth keyboards","Shortcuts"};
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
  light=prefs.getBool("light",false);
  if(prefs.getBytesLength("style")==sizeof settings)prefs.getBytes("style",settings,sizeof settings);
  for(int i=0;i<6;i++)settings[i]%=counts[i];
  setType();
}
bool menuKey(int k){
  if(k==58){
    if(page==3)page=returnPage;
    else{returnPage=page;page=3;}
    return true;
  }
  if(page==3){if(k==41||k==40||k==80)page=returnPage;return true;}
  if(k==41){page=page==2?1:1-page;return true;}
  if(!page)return false;
  if(page==2){if(k==40||k==80)page=1;return true;}
  if(k==81)selection=(selection+1)%9;
  if(k==82)selection=(selection+8)%9;
  if(k==40||k==79||k==80){
    if(selection==8){returnPage=1;page=3;}
    else if(selection==7)page=2;
    else if(selection==6){light=!light;prefs.putBool("light",light);}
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
  if(page==3){
    const char* keys[]={"Esc","Arrow keys","Ctrl + S","Ctrl + Q","Up / Down","Left / Right","Enter","F1"};
    const char* actions[]={"Settings / back","Move cursor in draft","Save draft","Save and sleep","Select setting","Change setting","Confirm or open","Toggle shortcuts"};
    screen->setFont(u8g2_font_helvB12_tr);
    screen->drawStr(18,54,"Keyboard shortcuts");
    for(int i=0;i<8;i++){
      int y=82+i*25;
      screen->setFont(u8g2_font_helvB10_tr);
      screen->drawStr(18,y,keys[i]);
      screen->setFont(u8g2_font_helvR10_tr);
      screen->drawStr(150,y,actions[i]);
    }
    return;
  }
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
  for(int i=0;i<9;i++){
    int y=46+22*i;
    if(i==selection){screen->drawBox(9,y-15,382,21);screen->setDrawColor(0);}
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(20,y,labels[i]);
    rightText(378,y,i>=7?">":i==6?(light?"Light":"Dark"):values[i][settings[i]]);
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
  else if(page)strcpy(status,page>=2?"Esc   Back        Hold Menu for shortcuts":"Up / Down   Select      Left / Right   Change      Esc   Done");
  else if(!mounted)snprintf(status,sizeof status,"%s     Esc  Settings     F1  Help",storageError);
  else{
    int words=0;bool inside=false;
    for(char c:editor.body){bool letter=c>' ';words+=letter&&!inside;inside=letter;}
    String count=settings[4]?String(words)+" words     ":"";
    snprintf(status,sizeof status,"%s%s",count.c_str(),editor.body.size()==65536?"Full":dirty?"Unsaved":"Ready");
    rightText(385,289,"Ctrl+S  Save    Esc  Settings    F1  Help");
  }
  screen->drawStr(13,289,status);
  present();
}
