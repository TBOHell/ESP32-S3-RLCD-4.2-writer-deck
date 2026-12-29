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
  layout.margin=settings[3]?48:24;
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
// Selected words are shown inverted.
void highlight(int left,int top,int right,int height){
  screen->setDrawColor(2);
  screen->drawBox(left,top,right-left,height);
  screen->setDrawColor(1);
}
const int edge=24; // Shared by every screen except the draft's own margins.
void text(int y,const uint8_t* font,const char* words){
  screen->setFont(font);
  screen->drawUTF8(edge,y,words);
}
void centered(int y,const uint8_t* font,const char* words){
  screen->setFont(font);
  screen->drawUTF8((400-screen->getUTF8Width(words))/2,y,words);
}
void drawShortcuts(){
  static const char* const rows[][2]={
    {"Esc","Settings, or back"},{"F1","This page"},{"F2","Your texts"},
    {"Ctrl  S","Save now"},
    {"Shift   arrows","Select"},{"Ctrl  X  C  V","Cut, copy, paste"},
    {"Page Up, Down","Previous or next paragraph"},
    {"Ctrl  Page Up, Down","Top or bottom"},
    {"Right Alt   -  .","Em dash, ellipsis"},
    {"Right Alt   '  [  ]","Curly apostrophe and quotes"},
    {"Right Alt   letter","Accent, as in caf\u00e9"}};
  int y=52;
  screen->setFont(u8g2_font_helvR10_te);
  for(auto& row:rows){
    screen->drawUTF8(edge,y,row[0]);
    screen->drawUTF8(168,y,row[1]);
    y+=20;
  }
}
// One line in the current font, cut off before limit. Returns where it ended.
int line(int x,int y,int limit,utf8::Text words){
  for(size_t i=0;i<words.size();){
    uint32_t cp=utf8::take(words,i);
    int w=cp<128?u8g2_GetGlyphWidth(screen->getU8g2(),cp):unicodeWidth(cp);
    if(w<=0){
      if(utf8::prop(cp)==utf8::Extend)continue;
      cp=utf8::invalid;w=9;
    }
    if(x+w>limit)break;
    if(x>=0)paintGlyph(x,y,{i,cp,w});
    x+=w;
  }
  return x;
}
const char* textProblem=nullptr;
void drawTexts(){
  if(!listed)return; // The open text is being saved first.
  int first=textRow/textRows*textRows;
  for(int i=first;i<std::min(textCount,first+textRows);i++){
    int y=50+21*(i-first);
    if(i==textRow)screen->drawDisc(edge+3,y-5,3);
    screen->setFont(u8g2_font_helvR10_te);
    if(!i){screen->drawStr(edge+18,y,"New text");continue;}
    TextFile& file=texts[i-1];
    int x=line(edge+18,y,230,title(file.name));
    screen->setFont(u8g2_font_helvR08_te);
    line(std::max(170,x+16),y,400-edge,preview(file));
  }
  if(textProblem)text(264,u8g2_font_helvR10_te,textProblem);
}
Editor naming;
std::string renaming; // The file that gets the name.
void startNaming(const std::string& name){
  renaming=name;
  naming=Editor{};
  if(!unnamed(name))naming.body=title(name);
  naming.pos=naming.body.size();
  textProblem=nullptr;
  nameReturn=page;
  page=NamePage;
}
// Returns whether the name or the cursor changed.
bool nameKey(int k,int m){
  if(k==40||k==43)return false;
  Editor was=naming;
  naming.key(k,m);
  if(!nameAllowed(naming.body)||(naming.body.size()>60&&naming.body.size()>was.body.size()))naming=was;
  if(naming.body!=was.body)textProblem=nullptr;
  return naming.pos!=was.pos||naming.mark!=was.mark||naming.body!=was.body;
}
void drawName(){
  text(96,u8g2_font_helvR14_te,"Name this text");
  screen->setFont(u8g2_font_helvR12_te);
  utf8::Text name=naming.body;
  // Measure off the screen, then slide a long name so the cursor stays in view.
  auto width=[&](size_t end){return line(-20000,0,20000,name.substr(0,end))+20000;};
  int caret=width(naming.pos);
  int x=edge-std::max(0,caret-(396-2*edge));
  line(x,140,400-edge,name);
  if(naming.selected()){
    int left=std::max(0,x+width(naming.from())),right=std::min(400,x+width(naming.to()));
    highlight(left,126,right,18);
  }else screen->drawVLine(x+caret,127,16);
  screen->drawHLine(edge,148,400-2*edge);
  if(textProblem)text(178,u8g2_font_helvR10_te,textProblem);
  else if(naming.body.empty()&&unnamed(renaming))text(178,u8g2_font_helvR10_te,("Leave it empty to keep "+title(renaming)+".").c_str());
}
void drawDelete(){
  TextFile& file=texts[textRow-1];
  text(96,u8g2_font_helvR14_te,"Delete this text?");
  screen->setFont(u8g2_font_helvR12_te);
  line(edge,130,400-edge,title(file.name));
  screen->setFont(u8g2_font_helvR08_te);
  line(edge,150,400-edge,preview(file));
  text(190,u8g2_font_helvR10_te,sameName(file.name,openName())?
    "You have this text open. This cannot be undone.":"This cannot be undone.");
}
void drawKeyboards(){
  int n=std::min<int>(6,prefs.getUChar("bonds",0));
  screen->setFont(u8g2_font_helvR12_te);
  if(!n)screen->drawStr(edge,60,"No saved keyboards yet");
  for(int i=0;i<n;i++)
    screen->drawUTF8(edge,60+28*i,prefs.getString(("peer"+String(i)).c_str(),"").c_str());
  text(258,u8g2_font_helvR10_te,keyboards?"To add another, turn this one off, then press Pair.":"To add one, press Pair.");
}
void drawSettings(){
  screen->setFont(u8g2_font_helvR10_te);
  for(int i=0;i<Rows;i++){
    int y=50+21*i;
    if(i==selection)screen->drawDisc(edge+3,y-5,3);
    screen->drawStr(edge+18,y,labels[i]);
    if(i<=Appearance)rightText(400-edge,y,i==Appearance?(light?"Light":"Dark"):values[i][settings[i]]);
  }
  screen->setFont(fonts[settings[0]][settings[1]]);
  screen->drawStr(layout.margin,257,"The day began quietly.");
}
void drawDraft(int inset,int height){
  screen->setFont(fonts[settings[0]][settings[1]]);
  size_t start=layout.view(editor.body,editor.pos,height);
  for(int line=0;line<height/layout.stride&&start<=editor.body.size();line++){
    int y=inset+layout.stride*(line+1)-5,x=layout.margin;
    int left=-1,right=0; // The selected part of this line.
    size_t end=layout.next(editor.body,start);
    for(size_t i=start;i<end;){
      bool selected=i>=editor.from()&&i<editor.to();
      if(selected&&left<0)left=x;
      if(selected)right=x+5; // Enough to show a selected line break.
      if(i==editor.pos&&!editor.selected())screen->drawVLine(x-1,y-screen->getAscent(),screen->getAscent()+3);
      if(i==editor.body.size()||editor.body[i]=='\n')break;
      auto glyph=layout.glyph(editor.body,i);
      if(glyph.cp==0x2028||glyph.cp==0x2029)break;
      paintGlyph(x,y,glyph);
      x+=glyph.pixels;
      if(selected)right=x;
      i=glyph.end;
    }
    if(left>=0)highlight(left,y+5-layout.stride,right,layout.stride);
    start=end;
  }
}
// Front view, USB on the right. V2 centers: (36.25 + 10*n - 1.5) * 400 / 84.8.
void buttonLabel(int x,const char* label){
  screen->setFont(u8g2_font_helvR08_te);
  screen->drawVLine(x,0,6);
  screen->drawStr(x-screen->getStrWidth(label)/2,20,label);
}
// Shown until a keyboard connects, so setup needs only the deck's buttons.
void drawPairing(){
  if(passkey){
    char code[8];
    snprintf(code,sizeof code,"%06lu",(unsigned long)passkey);
    centered(158,u8g2_font_logisoso42_tn,code);
    centered(208,u8g2_font_helvR12_te,"Type this on your keyboard, then Enter");
    return;
  }
  centered(112,u8g2_font_helvR14_te,"Put your keyboard in pairing mode");
  centered(142,u8g2_font_helvR12_te,"A code to type will appear here");
  centered(222,u8g2_font_helvR08_te,"The keyboard must support Bluetooth LE.");
  centered(238,u8g2_font_helvR08_te,"For a USB keyboard, unplug any computer, then hold Pair.");
}
void drawProblem(){
  bool missing=!strcmp(storageError,"SD mount failed");
  text(130,u8g2_font_helvR14_te,missing?"No memory card found":storageError);
  text(160,u8g2_font_helvR10_te,missing?
    "Insert a FAT32 card and restart.":powerState.stop?
    "Connect power, then restart.":"Check /DECK on a computer, then restart.");
}
void drawRecovery(){
  char info[64];
  snprintf(info,sizeof info,"The last save left a copy of %u bytes.",(unsigned)recoveredSize);
  text(76,u8g2_font_helvR14_te,"Interrupted save");
  text(108,u8g2_font_helvR10_te,info);
  text(130,u8g2_font_helvR10_te,"It may be incomplete.");
  text(178,u8g2_font_helvR10_te,"Enter    Continue with the saved draft");
  text(203,u8g2_font_helvR10_te,"R          Use the recovered copy as draft");
  if(recoveryProblem)text(240,u8g2_font_helvR10_te,recoveryProblem);
}
// The processor cannot sense the power button, so the page says how to start again.
void drawSleep(){
  screen->clearBuffer();
  buttonLabel(211,"Power");
  centered(150,u8g2_font_helvR12_te,powerState.stop?"Low battery. Please charge.":mounted?"Asleep. Your words are saved.":"Asleep.");
  if(!powerState.stop)centered(174,u8g2_font_helvR10_te,"Turn it off and on with Power to write.");
  present();
}
void drawFooter(const char* alert){
  char count[80];
  const char* status=alert;
  bool writing=mounted&&!page&&!offerRecovery;
  if(!status&&!keyboards)status=connection;
  if(!status&&writing&&editor.body.empty())status="Esc  Settings     F2  Texts";
  if(!status&&page==NamePage)status="Enter  Keep name     Esc  Cancel";
  if(!status&&page==DeletePage)status="Enter  Delete     Esc  Keep";
  if(!status&&page==TextsPage&&listed){
    int n=snprintf(count,sizeof count,textRow?"Enter  Open     R  Rename     Backspace  Delete":"Enter  Start");
    if(textCount>textRows)snprintf(count+n,sizeof count-n,"     %d of %d",textRow+1,textCount);
    status=count;
  }
  if(!status&&writing&&settings[4]){
    snprintf(count,sizeof count,editor.words==1?"%d word":"%d words",editor.words);
    status=count;
  }
  int x=edge;
  if(status){
    text(289,u8g2_font_helvR08_te,status);
    x+=screen->getUTF8Width(status)+8;
  }
  // The dot means there are words the card does not hold yet.
  if(saves.dirty())screen->drawDisc(x+2,285,2);
  if(writing&&keyboards){
    screen->setFont(u8g2_font_helvR08_te);
    screen->drawUTF8(344-screen->getUTF8Width("F1"),289,"F1");
  }
  drawBattery();
}
void draw(){
  screen->clearBuffer();
  const char* alert=saves.failures?"Save failed. Check the card, then Ctrl+S":
    dropped?"Missed input. Check text, Esc clears":
    powerState.warning?"Low battery. Connect power":
    editor.limit?"Not enough space":
    editor.body.size()==65536?"Draft full":nullptr;
  bool setup=passkey||(pairing&&!keyboards&&!page&&mounted);
  // The buttons are named whenever they matter, and stay quiet while writing.
  bool named=page||setup||!keyboards||!mounted||offerRecovery;
  if(named){
    if(!passkey)buttonLabel(164,page?"Back":"Menu");
    buttonLabel(211,"Power");
    if(!keyboards)buttonLabel(258,"Pair");
  }
  if(setup)drawPairing();
  else if(page==1)drawSettings();
  else if(page==2)drawKeyboards();
  else if(page==3)drawShortcuts();
  else if(page==TextsPage)drawTexts();
  else if(page==NamePage)drawName();
  else if(page==DeletePage)drawDelete();
  else if(!mounted)drawProblem();
  else if(offerRecovery)drawRecovery();
  else if(named)drawDraft(30,232);
  else drawDraft(12,254);
  drawFooter(alert);
  present();
}
