#pragma once
#include <NimBLEDevice.h>
#include <atomic>
#include "policy.h"
#include <Preferences.h>
#include "usb/hid_host.h"
struct Key {uint8_t code,mods;};
QueueHandle_t keys;
std::atomic<uint32_t> pairRequested{0};
std::atomic<bool> pairing{false};
std::atomic<int> keyboards{0};
std::atomic<bool> dropped{false};
std::atomic<const char*> connection{"Starting"};
std::atomic<uint32_t> passkey{0};
std::atomic<bool> inputFailed[3]{}; // By input mode. The next press tries again.
#include "reports.h"
#include "keymap.h"
Keymap keymap;
std::atomic<uint32_t> keyReports{0},keyReportSize{0};
std::atomic<int> keyChannels{0};
std::atomic<bool> bootKeys{false};
void usbEvent(hid_host_device_handle_t d,hid_host_interface_event_t e,void*){
  if(e==HID_HOST_INTERFACE_EVENT_DISCONNECTED){
    hid_host_device_close(d);
    --keyboards;
    connection="Keyboard disconnected";
    memset(lastKeys,0,6);
    repeatHeld=0;
  }else if(e==HID_HOST_INTERFACE_EVENT_INPUT_REPORT){
    uint8_t b[64];size_t n;
    if(!hid_host_device_get_raw_input_report_data(d,b,sizeof b,&n))report(b,n);
  }
}
void attached(hid_host_device_handle_t d,hid_host_driver_event_t,void*){
  hid_host_dev_params_t p{};
  if(hid_host_device_get_params(d,&p)||p.proto!=HID_PROTOCOL_KEYBOARD)return;
  hid_host_device_config_t cfg{usbEvent,nullptr};
  if(hid_host_device_open(d,&cfg))return;
  ++keyboards; // Closing always reports a disconnect, which takes this back.
  if(hid_class_request_set_protocol(d,HID_REPORT_PROTOCOL_BOOT)||hid_host_device_start(d)){
    hid_host_device_close(d);connection="USB keyboard not supported";
  }else connection="USB keyboard";
}
void usbTask(void*){
  connection="Waiting for a USB keyboard";
  usb_host_config_t cfg{};
  cfg.intr_flags=ESP_INTR_FLAG_LEVEL1;
  hid_host_driver_config_t hid{true,5,4096,0,attached,nullptr};
  bool host=!usb_host_install(&cfg);
  if(!host||hid_host_install(&hid)){
    if(host)usb_host_uninstall();
    connection="USB could not start";inputFailed[2]=true;vTaskDelete(nullptr);return;
  }
  for(;;){uint32_t flags;usb_host_lib_handle_events(portMAX_DELAY,&flags);}
}
class PasskeyPrompt:public NimBLEClientCallbacks{
  uint32_t onPassKeyDisplay(NimBLEConnInfo&) override {
    uint32_t pin=100000+esp_random()%900000;
    passkey=pin;return pin;
  }
} passkeyPrompt;
void rememberBonds(String current="",String name=""){
  Preferences db;
  db.begin("writer",false);
  int count=min(6,NimBLEDevice::getNumBonds());
  for(int i=0;i<count;i++){
    String addr=NimBLEDevice::getBondedAddress(i).toString().c_str();
    String id=addr;
    id.replace(":","");
    if(addr==current && name.length())db.putString(id.c_str(),name.substring(0,16));
    db.putString(("peer"+String(i)).c_str(),db.getString(id.c_str(),"Keyboard"));
  }
  db.putUChar("bonds",count);
  db.end();
}
// Counts and sizes only, for the serial status line. Never what was typed.
void received(size_t n){++keyReports;keyReportSize=n;}
bool listen(NimBLERemoteService* svc){
  keyReports=keyReportSize=0;
  keyChannels=0;
  bootKeys=false;
  auto chars=svc->getCharacteristics(true); // A copy: later lookups must not change it.
  NimBLERemoteCharacteristic* mode=nullptr;
  std::string map;
  for(auto ch:chars)if(ch->getUUID()==NimBLEUUID((uint16_t)0x2a4b)){
    auto value=ch->readValue();
    map.assign((const char*)value.data(),value.length());
  }else if(ch->getUUID()==NimBLEUUID((uint16_t)0x2a4e))mode=ch;
  keymap.parse((const uint8_t*)map.data(),map.size());
  // Many keyboards accept boot mode but never use it, so prefer their own reports.
  if(keymap.fields.size()){
    uint8_t normal=1;
    if(mode)mode->writeValue(&normal,1,false);
    for(auto ch:chars){
      if(ch->getUUID()!=NimBLEUUID((uint16_t)0x2a4d)||!ch->canNotify())continue;
      uint8_t id=keymap.fields[0].id;
      if(auto ref=ch->getDescriptor(NimBLEUUID((uint16_t)0x2908))){
        auto value=ref->readValue();
        if(value.length()>=2){
          if(value.data()[1]!=1)continue; // Inputs only.
          id=value.data()[0];
        }
      }
      if(!keymap.has(id)||!ch->getDescriptor(NimBLEUUID((uint16_t)0x2902)))continue;
      if(ch->subscribe(true,[id](NimBLERemoteCharacteristic*,uint8_t* b,size_t n,bool){
        received(n);keymap.report(id,b,n);
      }))++keyChannels;
    }
    if(keyChannels)return true;
  }
  for(auto ch:chars){
    if(ch->getUUID()!=NimBLEUUID((uint16_t)0x2a22))continue;
    uint8_t boot=0;
    if(mode)mode->writeValue(&boot,1,false);
    bootKeys=ch->subscribe(true,[](NimBLERemoteCharacteristic*,uint8_t* b,size_t n,bool){
      received(n);report(b,n);
    });
    if(bootKeys)++keyChannels;
  }
  return bootKeys;
}
void bleTask(void*){
  NimBLEDevice::init("Writer Deck");
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityAuth(true,true,true);
  rememberBonds();
  auto scan=NimBLEDevice::getScan();
  scan->setActiveScan(true);
  auto client=NimBLEDevice::createClient();
  if(!client){connection="Bluetooth could not start";inputFailed[1]=true;vTaskDelete(nullptr);return;}
  client->setClientCallbacks(&passkeyPrompt,false);
  unsigned misses=0;
  for(;;){
    if(keyboards){pairing=false;delay(500);continue;} // A USB keyboard is in use.
    bool pairingWindow=pairingAllowed(NimBLEDevice::getNumBonds(),pairRequested,millis());
    pairing=pairingWindow;
    connection=pairingWindow?"Ready to pair":"Looking for your keyboard";
    auto results=scan->getResults(4000);
    bool connected=false;
    for(int i=0;i<results.getCount();i++){
      auto dev=results.getDevice(i);
      // Some keyboards advertise only their appearance, or nothing when reconnecting.
      if(!dev->isAdvertisingService(NimBLEUUID((uint16_t)0x1812))&&
         !(dev->haveAppearance()&&dev->getAppearance()==0x03c1)&&
         !NimBLEDevice::isBonded(dev->getAddress()))continue;
      connection="Connecting";
      if(!client->connect(dev))continue;
      if(!pairingWindow&&!NimBLEDevice::isBonded(client->getConnInfo().getIdAddress())){
        client->disconnect();
        delay(200);
        continue;
      }
      bool secured=client->secureConnection();
      passkey=0;
      if(!secured||!client->isConnected()){
        client->disconnect();
        if(pairingWindow){connection="Pairing failed";delay(3000);}
        break;
      }
      auto info=client->getConnInfo();
      if(!trustedLink(secured,info.isEncrypted(),info.isAuthenticated())){
        client->disconnect();
        connection="Pairing failed";
        delay(3000);
        break;
      }
      auto svc=client->getService("1812");
      bool ready=false;
      memset(lastKeys,0,6);
      repeatHeld=0;
      if(svc)ready=listen(svc);
      if(ready){
        rememberBonds(client->getConnInfo().getIdAddress().toString().c_str(),dev->getName().c_str());
        connected=true;
        pairRequested=0;
        pairing=false;
        ++keyboards;
        connection="Bluetooth keyboard";
        while(client->isConnected())delay(250);
        --keyboards;
        repeatHeld=0;
      }else{
        client->disconnect();
        connection="Keyboard not supported";
        delay(3000);
      }
      break;
    }
    scan->clearResults();
    if(connected)misses=0;
    else if(misses<5)++misses;
    // A press of Pair cuts the wait between scans short.
    uint32_t wait=pairingWindow||misses<3?500:misses<5?3000:10000,request=pairRequested;
    for(uint32_t t=0;t<wait&&request==pairRequested;t+=250)delay(250);
  }
}
