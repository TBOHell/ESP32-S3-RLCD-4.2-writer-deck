#pragma once
#include <algorithm>
// Waveshare ADC example: ADC1 CH3, 200k/100k divider, calibrated mV.
int batteryMV=0,bars=-1;
bool readBattery(){
  int samples[21];
  for(int& v:samples)v=3*analogReadMilliVolts(4);
  std::sort(samples,samples+21);
  int mv=0;
  for(int i=5;i<=15;i++)mv+=samples[i];
  mv=(mv+5)/11;
  int old=batteryMV;
  if(mv<2500||mv>4300){bars=-1;batteryMV=0;return old!=0;}
  batteryMV=old?(3*old+mv+2)/4:mv;
  // Voltage bands for a standard 4.2 V Li-ion cell, not percentages.
  const int threshold[]={3450,3650,3820,4000};
  int h=bars<0?0:25;
  if(bars<0)bars=0;
  while(bars<4&&batteryMV>=threshold[bars]+h)bars++;
  while(bars>0&&batteryMV<threshold[bars-1]-h)bars--;
  return (old+5)/10!=(batteryMV+5)/10;
}
void drawBattery(){
  screen->drawFrame(358,7,26,13);
  screen->drawBox(384,10,3,7);
  for(int i=0;i<bars;i++)screen->drawBox(361+5*i,10,4,7);
  if(bars<1)screen->drawStr(368,18,bars<0?"?":"!");
  char v[12];
  snprintf(v,sizeof v,"%d.%02d V",(batteryMV+5)/1000,((batteryMV+5)/10)%100);
  if(batteryMV)screen->drawStr(310,18,v);
}
