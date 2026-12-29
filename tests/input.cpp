#include "mock_controls.h"


int main() {
  // Sleep only when requested, saved, idle and not held.
  assert(sleepReady(true,false,false,false));
  assert(!sleepReady(true,false,false,true) && !sleepReady(true,true,false,false));
  assert(!sleepReady(true,false,true,false) && !sleepReady(false,false,false,false));
  assert(trustedLink(true,true,true));
  assert(!trustedLink(true,true,false) && !trustedLink(false,true,true));

  // A deck with no saved keyboard can always pair; otherwise a press opens 90 s.
  assert(pairingAllowed(0,0,5000000));
  assert(!pairingAllowed(1,0,100) && pairingAllowed(1,100,90099) && !pairingAllowed(1,100,90100));
  assert(pairingAllowed(1,UINT32_MAX-10,50) && pairingAllowed(1,101,100));
  // A connected computer is never dropped for USB host mode.
  assert(inputMode(2,true)==1 && inputMode(2,false)==2 && inputMode(1,true)==1);
  // The right button never sleeps a deck that has no keyboard.
  assert(rightButton(44,false)==Press::None && rightButton(44,true)==Press::None);
  assert(rightButton(45,false)==Press::Bluetooth && rightButton(900,false)==Press::Usb);
  assert(rightButton(45,true)==Press::Sleep && rightButton(2000,true)==Press::Sleep);

  // Either Ctrl key saves or sleeps. Nothing else does.
  assert(command(22,1)==Command::Save && command(22,16)==Command::Save && command(20,1)==Command::Sleep);
  assert(command(22,0)==Command::None && command(20,2)==Command::None && command(4,1)==Command::None);

  // Invalid reports are atomic; release clears held keys.
  memset(lastKeys,0,sizeof lastKeys);
  keys=0; dropped=false;
  uint8_t p[8]={0,0,0x20,0,0,0,0,0};
  report(p,8);
  assert(keys==1 && lastKeys[0]==0x20);
  report(nullptr,8);
  report(p,7);
  uint8_t badMod[8]={0,1,0x20,0,0,0,0,0};
  uint8_t badKey[8]={0,0,0x20,3,0,0,0,0};
  report(badMod,8);
  report(badKey,8);
  assert(keys==1 && lastKeys[0]==0x20);
  uint8_t zeros[8]={0};
  report(zeros,8);
  assert(keys==1 && lastKeys[0]==0);
  uint8_t full[8]={0,0,4,0x30,0x31,0x32,0x33,0x34};
  report(full,8);
  assert(keys==7);
  uint8_t next[8]={0,0,0x35,4,0x30,0x31,0x32,0x33};
  report(next,8);
  assert(keys==8 && lastKeys[0]==0x35);
  report(zeros,8);
  report(full,8);
  assert(keys==14);

  // Backspace counts as held until a report without it arrives.
  uint8_t back[8]={0,0,42,0,0,0,0,0};
  report(back,8);
  assert(repeatHeld==repeatBit(42));
  report(badKey,8);
  assert(repeatHeld==repeatBit(42));
  back[3]=81;
  report(back,8);
  assert(repeatHeld==(repeatBit(42)|repeatBit(81)));
  report(zeros,8);
  assert(!repeatHeld);
  // Only Backspace, the arrows, Page Up and Page Down repeat, each with its own bit.
  int bits=0,repeating=0;
  for(int k=0;k<256;k++)if(repeatBit(k)){assert(!(bits&repeatBit(k)));bits|=repeatBit(k);repeating++;}
  assert(repeating==7);
  // It waits half a second, repeats without catching up, and stops on release.
  for(int k:{42,75,78,79,80,81,82}){
    KeyRepeat r;
    const uint32_t gap=k==75||k==78?250:50; // Slow enough to follow the paragraphs.
    uint8_t held=repeatBit(k);
    assert(!r.due(held,1000));
    r.start(k,2,UINT32_MAX-100);
    assert(r.mods==2); // Shift keeps selecting while an arrow is held.
    assert(!r.due(held,398) && r.due(held,399) && !r.due(held,398+gap) && r.due(held,399+gap));
    assert(r.due(held,5000) && !r.due(held,5001));
    assert(!r.due(0x7f&~held,6000) && !r.due(held,7000)); // Another key does not keep it going.
    r.start(4,0,8000);
    assert(!r.due(0x7f,9000));
  }

  // Battery boundary, invalid reset, hysteresis and smoothing.
  batteryMV=0;bars=-1;adc=833;
  assert(!readBattery());
  assert(batteryMV==0 && bars==-1);
  adc=834;
  assert(readBattery());
  assert(batteryMV==2502 && bars==0);
  batteryMV=0;bars=-1;adc=1433;
  assert(readBattery());
  assert(batteryMV==4299 && bars==4);
  adc=1434;
  assert(readBattery());
  assert(batteryMV==0 && bars==-1);
  assert(!readBattery());

  bars=1;batteryMV=3675;adc=1225;
  assert(readBattery());
  assert(bars==2);
  bars=2;batteryMV=3627;adc=1209;
  assert(!readBattery());
  assert(bars==2);
  batteryMV=3624;adc=1208;
  assert(readBattery());
  assert(bars==1);
  batteryMV=4000;bars=4;adc=1267;
  assert(readBattery());
  assert(batteryMV==3950 && bars==3);
  return 0;
}
