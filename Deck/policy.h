#pragma once
#include <cstdint>
inline bool sleepReady(bool requested,bool unsaved,bool queued,bool held){
  return requested&&!unsaved&&!queued&&!held;
}
inline bool trustedLink(bool secure,bool encrypted,bool authenticated){
  return secure&&encrypted&&authenticated;
}
// With no saved keyboard, pairing stays open: the buttons must be enough.
inline bool pairingAllowed(int bonds,uint32_t opened,uint32_t now){
  return !bonds||(opened&&int32_t(now-opened)<90000);
}
// A computer and a USB keyboard need the same port. The computer keeps it.
inline int inputMode(int choice,bool computer){return choice==2&&computer?1:choice;}
enum class Press{None,Sleep,Bluetooth,Usb};
// The right button sleeps only while a keyboard is connected.
inline Press rightButton(uint32_t held,bool keyboard){
  if(held<45)return Press::None;
  if(keyboard)return Press::Sleep;
  return held>=900?Press::Usb:Press::Bluetooth;
}
// These work on every screen, whichever Ctrl key is held.
enum class Command{None,Save,Sleep};
inline Command command(int key,int mods){
  if(!(mods&0x11))return Command::None;
  return key==22?Command::Save:key==20?Command::Sleep:Command::None;
}
// Backspace, the arrows, Page Up and Page Down repeat while held. Each has a bit.
inline uint8_t repeatBit(int key){
  return key==42?1:key==75?32:key==78?64:key>=79&&key<=82?2<<(key-79):0;
}
// Repeats the last such key until it is released or anything else happens.
struct KeyRepeat{
  int key=0,mods=0;
  uint32_t next=0;
  void start(int k,int m,uint32_t now){key=repeatBit(k)?k:0;mods=m;next=now+500;}
  void stop(){key=0;}
  bool due(uint8_t held,uint32_t now){
    if(!(held&repeatBit(key)))stop();
    if(!key||int32_t(now-next)<0)return false;
    next=now+(key==75||key==78?250:50); // From now, so a slow screen update never builds up a backlog.
    return true;
  }
};
