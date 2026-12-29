#pragma once
#include <algorithm>
// Waveshare ADC example: ADC1 CH3, 200k/100k divider, calibrated mV.
#include "gauge.h"
// One outline that empties. A single dot inside means the reading is unusable.
void drawBattery(){
  screen->drawRFrame(354,281,22,9,2);
  if(bars>0)screen->drawBox(356,283,18*bars/4,5);
  else if(bars<0)screen->drawBox(364,285,2,1);
}
