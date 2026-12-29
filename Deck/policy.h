#pragma once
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
