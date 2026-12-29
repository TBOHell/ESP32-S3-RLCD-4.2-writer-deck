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
const uint8_t* fonts[][3]={{u8g2_font_ncenR10_te,u8g2_font_ncenR12_te,u8g2_font_ncenR14_te},
  {u8g2_font_helvR10_te,u8g2_font_helvR12_te,u8g2_font_helvR14_te}};
// U8g2 has a 16-bit glyph API. Never truncate a supplementary code point.
int unicodeWidth(uint32_t cp){
  if(cp>=0xffff)return 0;
  if(cp==0x2028||cp==0x2029)return 1;
  int w=u8g2_GetGlyphWidth(screen->getU8g2(),uint16_t(cp));
  if(w>0)return w;
  if(cp==0x2014)return layout.width['M'];
  if(cp==0x2013)return layout.width['n'];
  if(cp==0x2026)return layout.width['.']*3;
  if(cp>=0x2018&&cp<=0x201d)return cp<0x201c?5:9;
  return 0;
}
void paintGlyph(int x,int y,const Layout::Glyph& g){
  if(g.cp==9)return;
  if(g.cp==utf8::invalid){
    screen->drawFrame(x+1,y-9,std::max(3,g.pixels-2),10);
    return;
  }
  if(screen->drawGlyph(x,y,uint16_t(g.cp)))return;
  if(g.cp==0x2014||g.cp==0x2013)screen->drawHLine(x,y-4,g.pixels-1);
  else if(g.cp==0x2026)screen->drawStr(x,y,"...");
  else if(g.cp>=0x2018&&g.cp<=0x201d){
    int top=y-screen->getAscent();
    for(int offset=1;offset<g.pixels-1;offset+=4){
      bool open=g.cp==0x2018||g.cp==0x201c;
      screen->drawBox(x+offset,top+(open?2:0),2,2);
      screen->drawLine(x+offset,top+3,x+offset+2,top);
    }
  }
}
void setType(){
  layout.extendedWidth=unicodeWidth;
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
    const char* keys[]={"Esc","Arrow keys","Ctrl + S","Ctrl + Q","Up / Down","Left / Right","Enter","F1","F2","Right Alt + -  .","Right Alt + '  [  ]","Right Alt + letter"};
    const char* actions[]={"Settings / back","Move cursor in draft","Save draft","Save and sleep","Select setting","Change setting","Confirm or open","Toggle shortcuts","Toggle text-only view","Em dash, ellipsis","Apostrophe, curly quotes","Accent, as in caf\u00e9"};
    screen->setFont(u8g2_font_helvB12_tr);
    screen->drawStr(18,46,"Keyboard shortcuts");
    for(int i=0;i<12;i++){
      int y=65+i*18;
      screen->setFont(u8g2_font_helvB10_tr);
      screen->drawStr(18,y,keys[i]);
      screen->setFont(u8g2_font_helvR10_te);
      screen->drawUTF8(160,y,actions[i]);
    }
    return;
  }
  if(page==2){
    screen->setFont(u8g2_font_helvR10_tr);
    screen->drawStr(15,55,"Saved Bluetooth devices");
    screen->drawStr(15,258,keyboards?"To add another, turn this one off, then press Pair.":"To add one, press Pair.");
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
    for(size_t i=start;i<end;){
      if(i==editor.pos)screen->drawVLine(x-1,y-screen->getAscent(),screen->getAscent()+3);
      if(i==editor.body.size()||editor.body[i]=='\n')break;
      auto glyph=layout.glyph(editor.body,i);
      if(glyph.cp==0x2028||glyph.cp==0x2029)break;
      paintGlyph(x,y,glyph);
      x+=glyph.pixels;
      i=glyph.end;
    }
    start=end;
  }
}
// Front view, USB on the right. V2 centers: (36.25 + 10*n - 1.5) * 400 / 84.8.
void buttonLabel(int x,const char* label){
  screen->drawTriangle(x,1,x-3,5,x+3,5);
  screen->drawStr(x-screen->getStrWidth(label)/2,21,label);
}
// Shown until a keyboard connects, so setup needs only the deck's buttons.
void drawPairing(){
  screen->setFont(u8g2_font_helvB12_tr);
  if(passkey){
    char code[8];
    snprintf(code,sizeof code,"%06lu",(unsigned long)passkey);
    screen->drawStr(24,72,"Type this code on the keyboard");
    screen->setFont(u8g2_font_logisoso42_tn);
    screen->drawStr((400-screen->getStrWidth(code))/2,158,code);
    screen->setFont(u8g2_font_helvR12_tr);
    screen->drawStr(24,214,"Then press Enter on the keyboard.");
    return;
  }
  screen->drawStr(24,72,"Connect a Bluetooth keyboard");
  screen->setFont(u8g2_font_helvR12_tr);
  screen->drawStr(24,110,"1.  Put the keyboard in pairing mode.");
  screen->drawStr(24,138,"2.  Wait for a six-digit code here.");
  screen->drawStr(24,166,"3.  Type the code, then press Enter.");
  screen->setFont(u8g2_font_helvR10_tr);
  screen->drawStr(24,212,"It must support Bluetooth LE.");
  screen->drawStr(24,236,"USB keyboard: unplug any computer, then hold Pair.");
}
void draw(){
  screen->clearBuffer();
  const char* alert=saves.failures?"Save failed - Ctrl+S to retry":
    dropped?"Missed input - check text, Esc clears":
    powerState.warning?"Low battery - connect power":
    editor.limit?"Not enough space for character":
    editor.body.size()==65536?"Draft full":nullptr;
  bool setup=passkey||(pairing&&!keyboards&&!page&&mounted);
  if(focusMode && !page && mounted && !setup && !offerRecovery){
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
  buttonLabel(258,keyboards?"Sleep":"Pair");
  screen->setFont(u8g2_font_helvR08_tr);
  screen->drawStr(10,18,selected?connection.load():"Starting");
  drawBattery();
  screen->drawHLine(12,27,376);
  if(setup)drawPairing();
  else if(page)drawMenu();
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
  if(alert)strcpy(status,alert);
  else if(setup)strcpy(status,connection.load());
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
