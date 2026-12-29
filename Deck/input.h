#pragma once
#include <NimBLEDevice.h>
#include <atomic>
#include "policy.h"
#include <Preferences.h>
#include "usb/hid_host.h"
struct Key {uint8_t code,mods;};
QueueHandle_t keys;
bool manualPairing=false;
std::atomic<bool> dropped{false};
std::atomic<const char*> connection{"Starting"};
std::atomic<uint32_t> passkey{0};
#include "reports.h"
void usbEvent(hid_host_device_handle_t d,hid_host_interface_event_t e,void*){
  if(e==HID_HOST_INTERFACE_EVENT_DISCONNECTED){
    hid_host_device_close(d);
    connection="USB disconnected";
    memset(lastKeys,0,6);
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
  if(hid_class_request_set_protocol(d,HID_REPORT_PROTOCOL_BOOT)||hid_host_device_start(d)){
    hid_host_device_close(d);connection="USB unsupported";
  }else connection="USB keyboard";
}
void usbTask(void*){
  connection="USB waiting";
  usb_host_config_t cfg{};
  cfg.intr_flags=ESP_INTR_FLAG_LEVEL1;
  hid_host_driver_config_t hid{true,5,4096,0,attached,nullptr};
  if(usb_host_install(&cfg)||hid_host_install(&hid)){
    connection="USB failed";vTaskDelete(nullptr);return;
  }
  for(;;){uint32_t flags;usb_host_lib_handle_events(portMAX_DELAY,&flags);}
}
class Pairing:public NimBLEClientCallbacks{
  uint32_t onPassKeyDisplay(NimBLEConnInfo&) override {
    uint32_t pin=100000+esp_random()%900000;
    passkey=pin;return pin;
  }
} pairing;
void rememberBonds(String current="",String name=""){
  Preferences db;
  db.begin("writer",false);
  int count=min(6,NimBLEDevice::getNumBonds());
  for(int i=0;i<count;i++){
    String addr=NimBLEDevice::getBondedAddress(i).toString().c_str();
    String id=addr;
    id.replace(":","");
    if(addr==current && name.length())db.putString(id.c_str(),name.substring(0,16));
    String label=db.getString(id.c_str(),"Keyboard");
    db.putString(("peer"+String(i)).c_str(),label+"    "+addr);
  }
  db.putUChar("bonds",count);
  db.end();
}
void bleTask(void*){
  NimBLEDevice::init("Writer Deck");
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  NimBLEDevice::setSecurityAuth(true,true,true);
  rememberBonds();
  auto scan=NimBLEDevice::getScan();
  scan->setActiveScan(true);
  auto client=NimBLEDevice::createClient();
  if(!client){connection="BLE unavailable";vTaskDelete(nullptr);return;}
  client->setClientCallbacks(&pairing,false);
  unsigned misses=0;
  uint32_t started=millis();
  for(;;){
    bool pairingWindow=manualPairing&&millis()-started<90000;
    connection=pairingWindow?"BLE pairing":"BLE reconnect";
    auto results=scan->getResults(4000);
    bool connected=false;
    for(int i=0;i<results.getCount();i++){
      auto dev=results.getDevice(i);
      if(!dev->isAdvertisingService(NimBLEUUID((uint16_t)0x1812)))continue;
      connection="BLE connecting";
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
        break;
      }
      auto info=client->getConnInfo();
      if(!trustedLink(secured,info.isEncrypted(),info.isAuthenticated())){
        connection="Pairing failed";
        client->disconnect();
        break;
      }
      auto svc=client->getService("1812");
      bool ready=false;
      memset(lastKeys,0,6);
      if(svc){
        auto mode=svc->getCharacteristic("2a4e");
        auto boot=svc->getCharacteristic("2a22");
        uint8_t zero=0;
        auto notify=[](NimBLERemoteCharacteristic*,uint8_t* b,size_t n,bool){report(b,n);};
        if(mode && boot && mode->writeValue(&zero,1,false))ready=boot->subscribe(true,notify);
        else for(auto ch:svc->getCharacteristics(true))
          if(ch->getUUID()==NimBLEUUID((uint16_t)0x2a4d)&&ch->canNotify())
            ready=ch->subscribe(true,notify)||ready;
      }
      if(ready){
        rememberBonds(client->getConnInfo().getIdAddress().toString().c_str(),dev->getName().c_str());
        connected=true;
        manualPairing=false;
        connection="BLE keyboard";
        while(client->isConnected())delay(250);
      }else client->disconnect();
      break;
    }
    scan->clearResults();
    if(connected)misses=0;
    else if(misses<5)++misses;
    delay(pairingWindow||misses<3?500:misses<5?3000:10000);
  }
}
