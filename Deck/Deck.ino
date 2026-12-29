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

#include "battery.h"
#include "ui.h"
void setup(){
  diagnostics.begin(115200);
  pinMode(0,INPUT_PULLUP);
  pinMode(18,INPUT_PULLUP);
  keys=xQueueCreate(128,sizeof(Key));
  lcd.begin(0,U8G2_R1);
  screen=lcd.getU8g2();
  initUI();
  analogSetPinAttenuation(4,ADC_11db);
  readBattery();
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
  static uint32_t lastSample=0;
  if(now-lastSample>=5000){lastSample=now;refresh=readBattery();}
  static bool menuHeld=true,armed=false;
  static uint32_t menuEdge=0;
  bool pressed=!digitalRead(18);
  if(pressed!=menuHeld && now-menuEdge>=45){
    menuHeld=pressed;
    menuEdge=now;
    if(pressed){armed=true;activity=now;}
    else if(armed){menuKey(41);refresh=true;armed=false;}
  }
  if(menuHeld&&armed&&now-menuEdge>=700){
    menuKey(58);refresh=true;armed=false;
  }
  if(selected){
    if(!digitalRead(0)){if(!down)down=now;}
    else if(down){sleepNow=now-down>=45;down=0;}
  }else{
    static int mode=prefs.getUChar("mode",0);
    if(diagnostics.available() && diagnostics.read()=='?'){
      mode=0;
      diagnostics.printf("Writer Deck | display init complete | draft %s | PSRAM %u bytes | battery %d mV\n",
                         mounted?"ready":storageError,ESP.getPsramSize(),batteryMV);
    }
    if(!digitalRead(0)){if(!down)down=now;}
    else if(down||(mode&&now-activity>=6000)){
      if(!down||now-down>40){
        int choice=down?(now-down>=900?2:1):mode;
        if(choice!=mode)prefs.putUChar("mode",choice);
        selected=true;
        refresh=true;
        diagnostics.end();
        activity=now;
        xTaskCreate(choice==2?usbTask:bleTask,"keyboard",8192,nullptr,4,nullptr);
      }
      down=0;
    }
  }
  Key k;
  for(int batch=0;batch<32&&xQueueReceive(keys,&k,0);batch++){
    sleepNow=false;
    activity=now;
    refresh=true;
    if(menuKey(k.code)||!mounted)continue;
    if(k.code==81||k.code==82){
      editor.pos=layout.vertical(editor.body,editor.pos,k.code==82);
      continue;
    }
    if(k.mods&0x11){
      save|=k.code==22;
      sleepNow|=k.code==20;
    }else if(editor.key(k.code,k.mods)){
      if(!dirty)firstChange=now;
      dirty=true;changed=now;
    }
    refresh=true;
  }
  sleepNow|=now-activity>=minutes[settings[5]]*60000UL;
  if(dirty&&(save||sleepNow||now-changed>=1200||now-firstChange>=10000)
     &&(!failed||save||now-attempt>=5000)){
    attempt=now;
    failed=dirty=!saveDraft();
    refresh=true;
  }
  if(sleepReady(sleepNow,dirty,uxQueueMessagesWaiting(keys)!=0,!digitalRead(0)||!digitalRead(18))){
    if(mounted)SD_MMC.end();
    screen->clearBuffer();
    screen->setFont(u8g2_font_8x13_tf);
    buttonLabel(164,"Wake");
    buttonLabel(211,"Power");
    screen->drawStr(96,150,"Sleeping - press Wake");
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_18,0);
    present();
    esp_deep_sleep_start();
  }
  if(refresh||previous!=connection||pin!=passkey){
    previous=connection;pin=passkey;draw();
  }
  delay(8);
}
