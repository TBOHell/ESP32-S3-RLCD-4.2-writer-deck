#pragma once
#include <algorithm>
// Waveshare ADC example: ADC1 CH3, 200k/100k divider, calibrated mV.
#include "gauge.h"
void drawBattery(){
  screen->drawFrame(358,7,26,13);
  screen->drawBox(384,10,3,7);
  for(int i=0;i<bars;i++)screen->drawBox(361+5*i,10,4,7);
  if(bars<1)screen->drawStr(368,18,bars<0?"?":"!");
  char v[12];
  snprintf(v,sizeof v,"%d.%02d V",(batteryMV+5)/1000,((batteryMV+5)/10)%100);
  if(batteryMV)screen->drawStr(310,18,v);
}
