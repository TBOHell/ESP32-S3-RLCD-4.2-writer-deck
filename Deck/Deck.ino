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
#include "texts.h"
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
  useText(prefs.getString("text","DRAFT.TXT").c_str());
  if(!powerState.stop)mounted=loadDraft();
  if(mounted)restoreClipboard();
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
  // Full speed to write and draw, slow while waiting for the next key.
  setCpuFrequencyMhz(uxQueueMessagesWaiting(keys)||now-activity<3000?240:80);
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
    diagnostics.printf("Screen: pass every %lu us | last send %lu us, longest %lu us | %lu without signal\n",
                       (unsigned long)lcd.framePeriod,(unsigned long)lcd.sendTime,
                       (unsigned long)lcd.longestSend,(unsigned long)lcd.missedFrames);
    diagnostics.printf("Processor: %lu MHz\n",(unsigned long)getCpuFrequencyMhz());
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
  static int repeatPage=0;
  static std::string focus; // The row to select in the list.
  static bool named=false,asked=false; // A name was entered; this text was asked about.
  static int column=-1; // Where Up and Down aim, in pixels.
  auto edit=[&](int code,int mods){
    size_t was=editor.pos,mark=editor.mark;
    if(code==81||code==82){
      editor.limit=false;
      screen->setFont(fonts[settings[0]][settings[1]]);
      editor.hold(mods&0x22);
      editor.pos=layout.vertical(editor.body,was,code==82,&column);
      return editor.pos!=was;
    }
    column=-1;
    if(!editor.key(code,mods))return editor.pos!=was||editor.mark!=mark;
    layout.invalidate(editor.changeAt);
    saves.edit(now);
    return true;
  };
  // Keys that act the same when pressed and when held.
  auto act=[&](int code,int mods){
    if(page==NamePage)return nameKey(code,mods);
    if(page!=TextsPage)return edit(code,mods);
    int was=textRow;
    menuKey(code);
    return textRow!=was;
  };
  Key k;
  // After Enter on a text, a name or a deletion, later keys wait for the result.
  for(int batch=0;batch<32&&!chosen&&!named&&!removing&&xQueueReceive(keys,&k,0);batch++){
    sleepPending=sleepNow=false;
    activity=now;
    refresh=true;
    repeat.stop();
    if(dropped&&k.code==41){dropped=false;continue;}
    Command cmd=command(k.code,k.mods);
    if(cmd!=Command::None&&mounted&&!offerRecovery){
      save|=cmd==Command::Save;
      sleepNow=cmd==Command::Sleep;
      // The first time a text is saved by hand, ask for its name.
      if(save&&!page&&!asked&&!saves.failures&&!editor.body.empty()&&unnamed(openName())){
        asked=true;
        startNaming(openName());
      }
      continue;
    }
    if(k.code==59){
      if(!mounted||offerRecovery)continue;
      save=true; // The list shows only what the card holds.
      textProblem=nullptr;
      focus=openName();
    }
    if(page==NamePage&&k.code==40){
      std::string name=cleanName(naming.body);
      if(name.empty()||name==renaming)page=nameReturn;
      else named=true;
      continue;
    }
    if(page==TextsPage&&k.code==21&&listed&&textRow){
      startNaming(texts[textRow-1].name);
      continue;
    }
    if(page==TextsPage&&k.code==42){
      textProblem=nullptr;
      menuKey(42);
      continue;
    }
    if((page==NamePage||page==TextsPage)&&k.code!=41&&k.code!=58&&k.code!=59&&k.code!=40){
      if(act(k.code,k.mods)){repeat.start(k.code,k.mods,now);repeatPage=page;}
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
    if(edit(k.code,k.mods)){repeat.start(k.code,k.mods,now);repeatPage=0;}
  }
  // The list, opening and naming use the card, so they wait for the save worker.
  if(page!=TextsPage)chosen=false;
  if(page!=NamePage)named=false;
  if(page!=DeletePage)removing=false;
  if(named&&saves.failures){ // Never keep the keyboard waiting for a failing card.
    named=false;
    refresh=true;
    textProblem="The text is not saved yet.";
  }
  if(mounted&&!offerRecovery&&!saves.busy&&!saves.dirty()){
    if(chosen){
      chosen=false;
      refresh=true;
      std::string name=textRow?texts[textRow-1].name:"";
      if(textRow&&known&&sameName(name,openName()))page=0; // Already open.
      else if(openText(name)||(remount()&&openText(name))){
        prefs.putString("text",openName().c_str());
        layout.invalidate();
        recoveryProblem=nullptr;
        asked=false;
        page=0;
      }else textProblem="Cannot open this text. Check it on a computer.";
    }
    if(named){
      named=false;
      refresh=true;
      std::string name=cleanName(naming.body);
      Rename result=renameText(renaming,name);
      if(result==Rename::Failed&&remount())result=renameText(renaming,name);
      if(result==Rename::Done){
        prefs.putString("text",openName().c_str());
        focus=name;
        listed=false;
        page=nameReturn;
      }else textProblem=result==Rename::Taken?"That name is taken.":"Cannot rename. Check the card.";
    }
    if(removing){
      removing=false;
      refresh=true;
      std::string name=texts[textRow-1].name;
      focus=name;
      // No retry after a remount: it might be another card with a text of this name.
      if(deleteText(name)){
        focus=textRow<textCount-1?texts[textRow].name:textRow>1?texts[textRow-2].name:"";
        if(!known){ // The open text was deleted, so an empty one took its place.
          prefs.putString("text",openName().c_str());
          layout.invalidate();
          asked=false;
        }
      }else textProblem="Cannot delete. Check the card.";
      listed=false;
      page=TextsPage;
    }
    if(page==TextsPage&&!listed){
      listed=refresh=true;
      if(!listTexts())textProblem="Cannot read the card.";
      textCount=texts.size()+1;
      textRow=0;
      for(int i=1;i<textCount;i++)if(sameName(texts[i-1].name,focus))textRow=i;
    }
  }
  sleepNow|=sleepTap; // A key pressed at the same moment does not cancel the button.
  if(page!=repeatPage||sleepNow||sleepPending)repeat.stop();
  if(page)column=-1; // The typeface may change.
  if(repeat.due(keyboards>0?repeatHeld.load():0,now)){
    if(act(repeat.key,repeat.mods)){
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
    if(mounted){
      keepClipboard();
      SD_MMC.end();
    }
    lcd.rest(powerState.stop);
    esp_deep_sleep_start();
  }
  if(refresh||previous!=connection||pin!=passkey||wasPairing!=pairing){
    previous=connection;pin=passkey;wasPairing=pairing;draw();
  }
  delay(8);
}
