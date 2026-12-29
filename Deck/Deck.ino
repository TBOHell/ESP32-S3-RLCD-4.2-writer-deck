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
const char* recoveryProblem=nullptr;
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
  else storageError="Low battery";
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
  if(inputFailed[choice].exchange(false))started[choice]=false;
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
  bool refresh=false,save=false,sleepNow=false,sleepTap=false;
  uint32_t now=millis();
  static uint32_t lastSample=0;
  bool ok;
  if(saves.busy&&xQueueReceive(resultQueue,&ok,0)){
    saves.finish(ok,now);
    refresh=true;
  }
  if(now-lastSample>=5000){
    lastSample=now;
    refresh|=readBattery();
    bool warning=powerState.warning;
    if(powerState.sample(trimmedMV)&&saves.dirty())saves.requested=true;
    refresh|=warning!=powerState.warning;
  }
  static bool menuHeld=true,armed=false;
  static uint32_t menuEdge=0;
  bool pressed=!digitalRead(18);
  if(pressed!=menuHeld && now-menuEdge>=45){
    menuHeld=pressed;
    menuEdge=now;
    if(pressed){armed=true;activity=now;sleepPending=false;}
    else if(armed){if(!passkey)menuKey(41);refresh=true;armed=false;}
  }
  if(menuHeld&&armed&&now-menuEdge>=700){
    if(!passkey)menuKey(58);refresh=true;armed=false;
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
      if(press==Press::Sleep)sleepTap=true;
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
  static KeyRepeat repeat;
  static int column=-1; // Where Up and Down aim, in pixels.
  auto edit=[&](int code,int mods){
    size_t was=editor.pos;
    if(code==81||code==82){
      editor.limit=false;
      screen->setFont(fonts[settings[0]][settings[1]]);
      editor.pos=layout.vertical(editor.body,was,code==82,&column);
      return editor.pos!=was;
    }
    column=-1;
    if(!editor.key(code,mods))return editor.pos!=was;
    layout.invalidate(editor.changeAt);
    saves.edit(now);
    return true;
  };
  Key k;
  for(int batch=0;batch<32&&xQueueReceive(keys,&k,0);batch++){
    sleepPending=sleepNow=false;
    activity=now;
    refresh=true;
    repeat.stop();
    if(dropped&&k.code==41){dropped=false;continue;}
    Command cmd=command(k.code,k.mods);
    if(cmd!=Command::None&&mounted&&!offerRecovery){
      save|=cmd==Command::Save;
      sleepNow=cmd==Command::Sleep;
      continue;
    }
    if(menuKey(k.code)||!mounted)continue;
    if(offerRecovery){
      // The save worker is idle here, so this may use the card.
      bool copy=k.code==21;
      if(!copy&&k.code!=40)continue;
      auto answer=copy?useCopy:keepDraft;
      offerRecovery=!answer()&&!(remount()&&answer());
      recoveryProblem=copy?"Cannot use the copy. Check it on a computer.":"Cannot keep the copy. Check the card.";
      if(copy&&!offerRecovery){
        layout.invalidate();
        saves.edit(now);
      }
      continue;
    }
    bool vertical=k.code==81||k.code==82;
    if(!(k.mods&0x11&&!vertical)&&edit(k.code,k.mods))repeat.start(k.code,now);
  }
  sleepNow|=sleepTap; // A key pressed at the same moment does not cancel the button.
  if(page||sleepNow||sleepPending)repeat.stop();
  if(page)column=-1; // The typeface may change.
  if(repeat.due(keyboards>0?repeatHeld.load():0,now)){
    if(edit(repeat.key,0)){
      activity=now;
      refresh=true;
    }else repeat.stop();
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
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_18,0);
    drawSleep();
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
