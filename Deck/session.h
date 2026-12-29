#pragma once
#include <cstdint>
struct SaveState {
  uint32_t revision=0,saved=0,inFlight=0,first=0,changed=0,attempt=0;
  unsigned failures=0;
  bool busy=false,requested=false;
  bool dirty()const{return revision!=saved;}
  void edit(uint32_t now){
    if(!dirty()||(busy&&revision==inFlight))first=now;
    ++revision;
    changed=now;
  }
  bool due(uint32_t now,bool sleep)const{
    if(busy||!dirty())return false;
    if(requested)return true;
    if(failures)return failures<=3 && now-attempt>=(5000u<<(failures-1));
    return sleep||now-changed>=1200||now-first>=10000;
  }
  void start(){
    requested=false;
    inFlight=revision;
    busy=true;
  }
  void finish(bool ok,uint32_t now){
    busy=false;
    attempt=now;
    if(ok){saved=inFlight;failures=0;if(!dirty())requested=false;}
    else ++failures;
  }
};

// Conservative operating policy. Use trimmed ADC readings, independent of icon smoothing.
struct PowerState{
  unsigned low=0,critical=0;
  bool warning=false,stop=false;
  bool sample(int mv){
    if(mv<2500||mv>4300){low=critical=0;return false;}
    if(mv>=3500){warning=stop=false;}
    low=mv<=3350?low+1:0;
    critical=mv<=3250?critical+1:0;
    bool checkpoint=low==3&&!warning;
    if(low>=3)warning=true;
    if(critical>=3)stop=true;
    return checkpoint;
  }
};
