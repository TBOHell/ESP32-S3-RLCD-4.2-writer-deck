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
  assert(menuKey(41)&&page==0);
  assert(!menuKey(4));

  // F2 opens and closes the list of texts from anywhere. Enter waits for the list.
  for(int from:{0,1,2,3}){
    page=from;listed=true;
    assert(menuKey(59)&&page==TextsPage&&!listed&&!chosen);
  }
  textCount=25;textRow=0;
  assert(menuKey(40)&&!chosen);
  listed=true;
  assert(menuKey(82)&&textRow==0&&menuKey(81)&&textRow==1&&menuKey(78)&&textRow==11);
  assert(menuKey(78)&&textRow==21&&menuKey(78)&&textRow==24&&menuKey(81)&&textRow==24);
  assert(menuKey(75)&&textRow==14&&menuKey(58)&&page==3&&menuKey(41)&&page==TextsPage&&listed&&textRow==14);
  assert(menuKey(40)&&chosen&&page==TextsPage);
  assert(menuKey(59)&&page==0&&!chosen);
  assert(menuKey(59)&&menuKey(41)&&page==0);
  // Backspace asks before deleting. Only Enter goes ahead, and New text has nothing to delete.
  page=TextsPage;listed=false;textRow=3;
  assert(menuKey(42)&&page==TextsPage);
  listed=true;textRow=0;
  assert(menuKey(42)&&page==TextsPage);
  textRow=3;
  assert(menuKey(42)&&page==DeletePage&&!removing);
  for(int k:{42,4,81,82,75,78,44})assert(menuKey(k)&&page==DeletePage&&!removing&&textRow==3);
  assert(menuKey(41)&&page==TextsPage&&!removing&&textRow==3);
  assert(menuKey(42)&&menuKey(40)&&removing&&page==DeletePage);
  assert(menuKey(59)&&page==TextsPage&&!removing);
  // Esc on the name screen goes back to where it was opened.
  for(int from:{0,int(TextsPage)}){
    page=NamePage;nameReturn=from;
    assert(menuKey(81)&&page==NamePage&&menuKey(58)&&page==3&&menuKey(58)&&page==NamePage);
    assert(menuKey(41)&&page==from);
  }
  return 0;
}
