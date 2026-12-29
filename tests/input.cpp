#include "mock_controls.h"


int main() {
  // Sleep only when requested, saved, idle and not held.
  assert(sleepReady(true,false,false,false));
  assert(!sleepReady(true,false,false,true) && !sleepReady(true,true,false,false));
  assert(!sleepReady(true,false,true,false) && !sleepReady(false,false,false,false));
  assert(trustedLink(true,true,true));
  assert(!trustedLink(true,true,false) && !trustedLink(false,true,true));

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
