#pragma once
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <random>
#include "../Deck/editor.h"
#include "../Deck/policy.h"
#include "../Deck/layout.h"
struct Key{uint8_t code,mods;};
int keys=0;
bool dropped=false;
Key lastSent{};
bool xQueueSend(int&,Key* k,int){lastSent=*k;return ++keys<=128;}
#include "../Deck/reports.h"
#include "../Deck/keymap.h"
struct {
  void putBool(const char*,bool){}
  void putBytes(const char*,void*,size_t){}
} prefs;
void setType(){}
int page=0,selection=0,returnPage=0;
bool light=false;
uint8_t settings[6]{};
const int counts[]={2,3,2,2,2,3};
#include "../Deck/menu.h"
int adc=0;
int analogReadMilliVolts(int){return adc;}
#include "../Deck/gauge.h"
