#include <cassert>
#include "../Deck/session.h"
int main(){
  SaveState s;
  s.edit(100);
  assert(!s.due(1299,false)&&s.due(1300,false));
  s.start();
  s.edit(1301);
  assert(!s.due(9999,true));
  s.finish(true,2000);
  assert(s.dirty()&&!s.due(2400,false)&&s.due(2400,true));
  uint32_t now=2500;
  for(unsigned i=0;i<4;i++){
    s.start();
    s.finish(false,now);
    assert(!s.due(now+4999,true));
    now+=5000u<<i;
    assert(s.due(now,true)==(i<3));
  }
  s.requested=true;
  assert(s.due(now,false));
  s.start();
  s.finish(true,now);
  assert(!s.dirty()&&!s.failures);
  s.edit(UINT32_MAX-500);
  assert(!s.due(698,false)&&s.due(699,false));
  for(unsigned i=0;i<=10;i++)s.edit(10000+1000*i);
  assert(s.due(20000,false));
  PowerState p;
  for(int i=0;i<10;i++){
    p.sample(3200);p.sample(4100);
    assert(!p.stop&&!p.warning);
  }
  p.sample(3350);p.sample(3340);
  assert(p.sample(3300)&&p.warning&&!p.stop);
  p.sample(3100);p.sample(3200);
  assert(!p.stop);
  p.sample(0);
  p.sample(3200);p.sample(3200);
  assert(!p.stop);
  p.sample(3200);assert(p.stop);
  p.sample(3390);assert(p.stop);
  p.sample(3500);assert(!p.stop&&!p.warning);
}
