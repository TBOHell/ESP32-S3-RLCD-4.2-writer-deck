#pragma once
int batteryMV=0,bars=-1,trimmedMV=0;
// Returns true only when the icon would change.
bool readBattery(){
  int samples[21];
  for(int& v:samples)v=3*analogReadMilliVolts(4);
  std::sort(samples,samples+21);
  int mv=0;
  for(int i=5;i<=15;i++)mv+=samples[i];
  mv=(mv+5)/11;
  trimmedMV=mv;
  const int old=batteryMV,oldBars=bars;
  if(mv<2500||mv>4300){bars=-1;batteryMV=0;return bars!=oldBars;}
  batteryMV=old?(3*old+mv+2)/4:mv;
  // Voltage bands for a standard 4.2 V Li-ion cell, not percentages.
  const int threshold[]={3450,3650,3820,4000};
  int h=bars<0?0:25;
  if(bars<0)bars=0;
  while(bars<4&&batteryMV>=threshold[bars]+h)bars++;
  while(bars>0&&batteryMV<threshold[bars-1]-h)bars--;
  return bars!=oldBars;
}
