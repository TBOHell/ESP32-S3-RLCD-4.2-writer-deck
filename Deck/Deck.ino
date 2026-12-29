#include <HWCDC.h>
#include "ST7305_U8g2.h"
#include <SD_MMC.h>
#include "input.h"
#include "editor.h"
#include <esp_sleep.h>

HWCDC diagnostics;
ST7305_U8g2 lcd;
U8G2* screen;
Editor editor;
#include "storage.h"
bool mounted=false,dirty=false,failed=false,selected=false;
uint32_t activity,changed,attempt;

void draw(){
  screen->clearBuffer();
  screen->setFont(u8g2_font_8x13_tf);
  const char* state=!mounted?"SD/file error":failed?"SAVE FAILED":dirty?"Unsaved":"Ready";
  screen->drawStr(6,14,state);
  screen->drawStr(140,14,connection);
  screen->drawHLine(5,20,390);
  // Keep the last 15 visual row offsets up to the cursor.
  size_t rows[15]={},row=0,start=0;
  for(size_t i=0;i<editor.pos;i++){
    if(editor.body[i]=='\n'||i-start==47){
      start=i+1;
      rows[++row%15]=start;
    }
  }
  size_t index=rows[row<15?0:(row+1)%15];
  bool finished=false;
  for(int y=37;y<=261&&!finished;y+=16){
    for(int x=7;x<391;x+=8){
      if(index==editor.pos)screen->drawVLine(x-1,y-11,14);
      if(index==editor.body.size()){finished=true;break;}
      char c=editor.body[index++];
      if(c=='\n')break;
      screen->drawGlyph(x,y,c);
    }
  }
  screen->drawHLine(5,275,390);
  char status[64];
  if(passkey)snprintf(status,sizeof status,"Type %06lu on keyboard + Enter",(unsigned long)passkey);
  else snprintf(status,sizeof status,"%s",dropped?"Input overflow - check text":!mounted?"Check FAT32 card and DRAFT.TXT, then reset":
    editor.body.size()==65536?"Full - 64 KiB limit":"DRAFT.TXT     Ctrl+S save    Ctrl+Q sleep");
  screen->drawStr(6,292,status);
  screen->sendBuffer();
}
void setup(){
  diagnostics.begin(115200);
  pinMode(0,INPUT_PULLUP);
  keys=xQueueCreate(128,sizeof(Key));
  lcd.begin(0,U8G2_R1);
  screen=lcd.getU8g2();
  mounted=loadDraft();
  activity=millis();
  draw();
}
void loop(){
  static uint32_t down=0,firstChange=0;
  static const char* previous=nullptr;
  static uint32_t pin=0;
  bool refresh=false,save=false,sleepNow=false;
  uint32_t now=millis();
  if(!selected){
    if(diagnostics.available() && diagnostics.read()=='?'){
      diagnostics.printf("Writer Deck | display init complete | draft %s | PSRAM %u bytes\n",
                         mounted?"ready":"unavailable",ESP.getPsramSize());
    }
    if(!digitalRead(0)){if(!down)down=now;}
    else if(down){
      if(now-down>40){
        selected=true;
        diagnostics.end();
        activity=now;
        xTaskCreate(now-down>=900?usbTask:bleTask,"keyboard",8192,nullptr,4,nullptr);
      }
      down=0;
    }
  }
  Key k;
  while(xQueueReceive(keys,&k,0)){
    activity=now;
    if(!mounted)continue;
    if(k.mods&0x11){
      save|=k.code==22;
      sleepNow|=k.code==20;
    }else if(editor.key(k.code,k.mods)){
      if(!dirty)firstChange=now;
      dirty=true;changed=now;
    }
    refresh=true;
  }
  sleepNow|=now-activity>=600000;
  if(dirty&&(save||sleepNow||now-changed>=1200||now-firstChange>=10000)
     &&(!failed||save||now-attempt>=5000)){
    attempt=now;
    failed=dirty=!saveDraft();
    refresh=true;
  }
  if(sleepNow&&!dirty&&digitalRead(0)){
    if(mounted)SD_MMC.end();
    screen->clearBuffer();
    screen->setFont(u8g2_font_8x13_tf);
    screen->drawStr(75,150,"Sleeping - RESET to wake");
    screen->sendBuffer();
    esp_deep_sleep_start();
  }
  if(refresh||previous!=connection||pin!=passkey){
    previous=connection;pin=passkey;draw();
  }
  delay(8);
}
