#pragma once
#include "layout.h"
Layout layout;
Preferences prefs;
int page=0,selection=0,returnPage=0;
bool light=true;
void present(){
  if(light){
    // Invert the packed monochrome frame once, including unused edge bits.
    auto* bytes=screen->getBufferPtr();
    const size_t size=8u*screen->getBufferTileWidth()*screen->getBufferTileHeight();
    for(size_t i=0;i<size;i++)bytes[i]^=0xff;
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
  layout.invalidate();
  screen->setFont(fonts[settings[0]][settings[1]]);
  for(int c=32;c<=126;c++)layout.width[c]=u8g2_GetGlyphWidth(screen->getU8g2(),c);
  layout.stride=19+settings[1]*4+settings[2]*5;
  layout.margin=settings[3]?40:14;
}
void initUI(){
  prefs.begin("writer",false);
  light=prefs.getBool("light",true);
  if(prefs.getBytesLength("style")==sizeof settings)prefs.getBytes("style",settings,sizeof settings);
  for(int i=0;i<6;i++)settings[i]%=counts[i];
  setType();
}
#include "menu.h"
void rightText(int x,int y,const char* text){
  screen->drawStr(x-screen->getStrWidth(text),y,text);
}
void drawMenu(){
  if(page==3){
    const char* keys[]={"Esc","Arrow keys","Ctrl + S","Ctrl + Q","Up / Down","Left / Right","Enter","F1","F2"};
    const char* actions[]={"Settings / back","Move cursor in draft","Save draft","Save and sleep","Select setting","Change setting","Confirm or open","Toggle shortcuts","Toggle text-only view"};
    screen->setFont(u8g2_font_helvB12_tr);
    screen->drawStr(18,54,"Keyboard shortcuts");
    for(int i=0;i<9;i++){
      int y=78+i*22;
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
void drawDraft(int inset=30,int height=232){
  screen->setFont(fonts[settings[0]][settings[1]]);
  size_t start=layout.cachedTop(editor.body,editor.pos,height);
  for(int line=0;line<height/layout.stride&&start<=editor.body.size();line++){
    int y=inset+layout.stride*(line+1)-5,x=layout.margin;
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
  const char* alert=saves.failures?"Save failed - Ctrl+S to retry":
    dropped?"Missed input - check text, Esc clears":
    powerState.warning?"Low battery - connect power":
    editor.body.size()==65536?"Draft full":nullptr;
  if(focusMode && !page && mounted && !passkey && !offerRecovery){
    if(!alert&&bars==0)alert="Low battery";
    drawDraft(8,alert?260:284);
    if(alert){
      screen->setFont(u8g2_font_helvB08_tr);
      screen->drawStr(14,289,alert);
    }
    present();
    return;
  }
  screen->setFont(u8g2_font_helvB08_tr);
  buttonLabel(164,page?"Back":"Menu");
  buttonLabel(211,"Power");
  buttonLabel(258,selected?"Sleep":"Input");
  screen->setFont(u8g2_font_helvR08_tr);
  screen->drawStr(10,18,selected?connection.load():"Tap BLE / Hold USB");
  drawBattery();
  screen->drawHLine(12,27,376);
  if(page)drawMenu();
  else if(!mounted){
    screen->setFont(u8g2_font_helvR12_tr);
    screen->drawStr(24,138,storageError);
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(24,169,!strcmp(storageError,"SD mount failed")?
      "Insert a FAT32 card and restart.":"Check /DECK on a computer, then restart.");
  }else if(offerRecovery){
    screen->setFont(u8g2_font_helvB12_tr);
    screen->drawStr(18,76,"Interrupted save");
    char info[64];
    snprintf(info,sizeof info,"Kept %s (%u bytes)",recovered,(unsigned)recoveredSize);
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(18,113,info);
    screen->drawStr(18,143,"This copy may be incomplete.");
    screen->drawStr(18,184,"Enter   Continue with the saved draft");
    screen->drawStr(18,211,recoveryReadFailed?"Cannot open copy. Check it on a computer.":"R         Use the recovered copy as draft");
  }else drawDraft();
  screen->drawHLine(12,270,376);
  screen->setFont(u8g2_font_helvR08_tr);
  char status[80];
  if(passkey)snprintf(status,sizeof status,"Type %06lu on keyboard + Enter",(unsigned long)passkey);
  else if(alert)strcpy(status,alert);
  else if(page)strcpy(status,page>=2?"Esc   Back        Hold Menu for shortcuts":"Up / Down   Select      Left / Right   Change      Esc   Done");
  else if(!mounted||offerRecovery)strcpy(status,"Esc  Settings     F1  Help");
  else{
    const char* state=saves.busy?"Saving":saves.dirty()?"Unsaved":"Ready";
    if(settings[4])snprintf(status,sizeof status,"%d words   %s",editor.words,state);
    else strcpy(status,state);
    rightText(385,289,"Ctrl+S  Save    Esc  Settings    F1  Help");
  }
  screen->drawStr(13,289,status);
  present();
}
