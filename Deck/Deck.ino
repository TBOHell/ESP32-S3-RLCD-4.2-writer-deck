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
#include "session.h"
SaveState saves;
PowerState powerState;
#include "writer.h"
bool mounted=false,selected=false,sleepPending=false;
bool recoveryReadFailed=false;
uint32_t activity;
bool serialOpen=true;

#include "battery.h"
#include "ui.h"
#include "diagnostics.h"
void setup(){
  diagnostics.begin(115200);
  pinMode(0,INPUT_PULLUP);
  pinMode(18,INPUT_PULLUP);
  keys=xQueueCreate(128,sizeof(Key));
  if(!keys){diagnostics.println("Input queue allocation failed");return;}
  lcd.begin(0,U8G2_R1);
  screen=lcd.getU8g2();
  initUI();
  analogSetPinAttenuation(4,ADC_11db);
  readBattery();
  powerState.sample(trimmedMV);
  if(powerState.critical){
    // Confirm a low reading before accessing the card on a depleted wake.
    for(int i=0;i<2;i++){delay(250);readBattery();powerState.sample(trimmedMV);}
  }
  if(!powerState.stop)mounted=loadDraft();
  else storageError="Low battery - please charge";
  if(mounted&&!startWriter()){
    mounted=false;
    storageError="Save worker unavailable";
  }
  activity=millis();
  draw();
}
// Never drop a connected computer: USB host mode waits until it is unplugged.
void startInput(int choice,bool pressed){
  static bool started[3]{};
  if(pressed){
    prefs.putUChar("mode",choice);
    page=returnPage=0;
  }
  choice=inputMode(choice,serialOpen&&HWCDC::isPlugged());
  if(pressed&&choice==1)pairRequested=std::max<uint32_t>(1,millis());
  if(!started[choice]){
    if(choice==2&&serialOpen){diagnostics.end();serialOpen=false;}
    started[choice]=xTaskCreate(choice==2?usbTask:bleTask,"keyboard",8192,nullptr,4,nullptr)==pdPASS;
    if(!started[choice]&&choice==2){diagnostics.begin(115200);serialOpen=true;}
  }
  selected|=started[choice];
}
void loop(){
  if(!keys){delay(500);return;}
  static uint32_t down=0;
  static const char* previous=nullptr;
  static uint32_t pin=0;
  static bool wasPairing=false;
  bool refresh=false,save=false,sleepNow=false;
  uint32_t now=millis();
  static uint32_t lastSample=0;
  bool ok;
  if(saves.busy&&xQueueReceive(resultQueue,&ok,0)){
    saves.finish(ok,now);
    refresh=true;
  }
  if(now-lastSample>=5000){
    lastSample=now;
    int oldBars=bars;
    bool changed=readBattery();
    bool warning=powerState.warning;
    if(powerState.sample(trimmedMV)&&saves.dirty())saves.requested=true;
    refresh|=oldBars!=bars||warning!=powerState.warning||
      (changed&&(!focusMode||page||!mounted));
  }
  static bool menuHeld=true,armed=false;
  static uint32_t menuEdge=0;
  bool pressed=!digitalRead(18);
  if(pressed!=menuHeld && now-menuEdge>=45){
    menuHeld=pressed;
    menuEdge=now;
    if(pressed){armed=true;activity=now;sleepPending=false;}
    else if(armed){menuKey(41);refresh=true;armed=false;}
  }
  if(menuHeld&&armed&&now-menuEdge>=700){
    menuKey(58);refresh=true;armed=false;
  }
  // Bluetooth is the first-boot default, so a new deck needs no other input.
  static int mode=prefs.getUChar("mode",1);
  int cmd=serialOpen&&diagnostics.available()?diagnostics.read():-1;
  if(cmd=='?'){
    mode=0;
    diagnostics.printf("Writer Deck v3 | display init complete | draft %s | PSRAM %u bytes | battery %d mV | %s\n",
                       mounted?"ready":storageError,ESP.getPsramSize(),batteryMV,connection.load());
    diagnostics.printf("Keyboard: %u key fields | %d channels%s | %lu reports, last %lu bytes\n",
                       (unsigned)keymap.fields.size(),keyChannels.load(),bootKeys?" (boot)":"",
                       (unsigned long)keyReports,(unsigned long)keyReportSize);
  }
  if(!selected&&cmd=='T')testUnicode();
  if(!selected&&cmd=='B'&&!mounted&&ESP.getPsramSize())benchmarkLayout();
  if(!powerState.stop){
    if(!digitalRead(0)){if(!down)down=now;}
    else if(down){
      Press press=rightButton(now-down,keyboards>0);
      down=0;
      if(press==Press::Sleep)sleepNow=true;
      else if(press!=Press::None){
        startInput(press==Press::Usb?2:1,true);
        activity=now;
        refresh=true;
      }
    }else if(!selected&&mode&&now-activity>=6000){
      startInput(mode,false);
      activity=now;
      refresh=true;
    }
  }
  static EraseRepeat erase;
  Key k;
  for(int batch=0;batch<32&&xQueueReceive(keys,&k,0);batch++){
    sleepPending=sleepNow=false;
    activity=now;
    refresh=true;
    erase.active=false;
    if(dropped&&k.code==41){dropped=false;continue;}
    if(menuKey(k.code)||!mounted)continue;
    if(offerRecovery){
      if(k.code==40)offerRecovery=false;
      if(k.code==21){
        if(readText(recovered)){
          offerRecovery=false;
          layout.invalidate();
          saves.edit(now);
        }else recoveryReadFailed=true;
      }
      continue;
    }
    if(k.code==81||k.code==82){
      screen->setFont(fonts[settings[0]][settings[1]]);
      editor.pos=layout.vertical(editor.body,editor.pos,k.code==82);
      continue;
    }
    if(k.mods&0x11){
      save|=k.code==22;
      sleepNow|=k.code==20;
    }else if(editor.key(k.code,k.mods)){
      layout.invalidate(editor.changeAt);
      saves.edit(now);
      if(k.code==42)erase.start(now);
    }
    refresh=true;
  }
  if(page||sleepNow||sleepPending)erase.active=false;
  if(erase.due(eraseHeld&&keyboards>0,now)){
    if(editor.key(42,0)){
      layout.invalidate(editor.changeAt);
      saves.edit(now);
      activity=now;
      refresh=true;
    }else erase.active=false;
  }
  sleepPending|=sleepNow;
  bool resting=sleepPending||powerState.stop||now-activity>=minutes[settings[5]]*60000UL;
  if(save&&saves.dirty())saves.requested=true;
  if(saves.due(now,resting)){
    beginSave();
    refresh=true;
  }
  if(sleepReady(resting,saves.dirty()||saves.busy,uxQueueMessagesWaiting(keys)!=0,!digitalRead(0)||!digitalRead(18))){
    // Recheck after the final display transfer, while the card is still mounted.
    screen->clearBuffer();
    screen->setFont(u8g2_font_8x13_tf);
    buttonLabel(164,"Wake");
    buttonLabel(211,"Power");
    screen->drawStr(70,150,powerState.stop?"Low battery - please charge":"Sleeping - press Wake");
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_18,0);
    present();
    if(uxQueueMessagesWaiting(keys)||!digitalRead(0)||!digitalRead(18)){
      sleepPending=false;
      activity=millis();
      draw();
      return;
    }
    if(mounted)SD_MMC.end();
    esp_deep_sleep_start();
  }
  if(refresh||previous!=connection||pin!=passkey||wasPairing!=pairing){
    previous=connection;pin=passkey;wasPairing=pairing;draw();
  }
  delay(8);
}
