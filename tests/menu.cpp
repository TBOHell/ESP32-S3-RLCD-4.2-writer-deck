#include "mock_controls.h"


int main(){
  auto reset=[](){ page=0; selection=0; returnPage=0; light=false; for(int i=0;i<6;i++)settings[i]=0; };
  reset();
  assert(!menuKey(40)&&!menuKey(81)&&page==0);
  assert(menuKey(41)&&page==1); assert(menuKey(41)&&page==0);
  assert(menuKey(58)&&page==3&&returnPage==0); assert(menuKey(81)&&page==3); assert(menuKey(41)&&page==0);
  assert(menuKey(58)&&page==3); assert(menuKey(58)&&page==0);

  reset(); assert(menuKey(41)&&page==1);
  assert(menuKey(58)&&page==3&&returnPage==1); assert(menuKey(41)&&page==1);
  assert(menuKey(58)&&page==3&&returnPage==1); assert(menuKey(40)&&page==1);

  for(int i=0;i<6;i++){
    reset(); assert(menuKey(41)&&page==1); selection=i;
    const int n=counts[i];
    for(int c=0;c<n;c++) assert(settings[i]==c&&menuKey(40)&&settings[i]==(c+1)%n);
    assert(settings[i]==0);
    assert(menuKey(80)&&settings[i]==n-1); assert(menuKey(79)&&settings[i]==0);
    assert(menuKey(40)&&settings[i]==1); assert(page==1&&selection==i);
  }

  reset(); assert(menuKey(41)&&page==1);
  assert(menuKey(82)&&selection==8); assert(menuKey(81)&&selection==0);
  assert(menuKey(81)&&selection==1); assert(menuKey(82)&&selection==0);
  selection=6; assert(!light);
  assert(menuKey(79)&&light&&page==1&&selection==6);
  assert(menuKey(40)&&!light); assert(menuKey(80)&&light);
  assert(menuKey(42)&&light&&page==1);

  reset(); assert(menuKey(41)&&page==1); selection=7;
  assert(menuKey(79)&&page==2&&selection==7);
  assert(menuKey(81)&&page==2&&selection==7); assert(menuKey(82)&&page==2&&selection==7);
  assert(menuKey(79)&&page==2); assert(menuKey(40)&&page==1);
  selection=7; assert(menuKey(80)&&page==2); assert(menuKey(41)&&page==1);
  selection=7; assert(menuKey(40)&&page==2);
  assert(menuKey(58)&&page==3&&returnPage==2); assert(menuKey(40)&&page==2);
  assert(menuKey(80)&&page==1);
  selection=7; assert(menuKey(40)&&page==2);
  assert(menuKey(58)&&page==3&&returnPage==2);
  assert(menuKey(41)&&page==2); assert(menuKey(41)&&page==1);

  reset(); assert(menuKey(41)&&page==1); selection=8; returnPage=2;
  int triggers[]={40,79,80};
  for(int k:triggers){
    assert(menuKey(k)&&page==3&&returnPage==1);
    assert(menuKey(81)&&page==3); assert(menuKey(41)&&page==1&&selection==8);
  }
  returnPage=2;
  assert(menuKey(40)&&page==3&&returnPage==1);
  assert(menuKey(40)&&page==1&&selection==8);
  assert(menuKey(58)&&page==3&&returnPage==1);
  assert(menuKey(42)&&page==3); assert(menuKey(58)&&page==1);
  assert(menuKey(59)&&page==0&&focusMode);
  assert(!menuKey(4));
  assert(menuKey(58)&&page==3);
  assert(menuKey(41)&&page==0&&focusMode);
  assert(menuKey(59)&&page==0&&!focusMode);
  for(int i=1;i<=3;i++){
    page=i;
    assert(menuKey(59)&&focusMode&&page==0);
    assert(menuKey(59)&&!focusMode);
  }
  return 0;
}
