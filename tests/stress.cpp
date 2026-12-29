#include "mock_controls.h"
int main(){
  for(int i=0;i<16;i++){
    assert(sleepReady(i&1,i&2,i&4,i&8)==(i==1));
    assert(trustedLink(i&1,i&2,i&4)==((i&7)==7));
  }
  std::mt19937 rng(7841);
  uint8_t packet[8]={0,0,4,4};
  report(packet,8);
  printf("Repeated key in one report generated %d event(s)\n",keys);
  bool unique=keys==1;
  report(packet,8);
  assert(keys==1);
  Editor e;
  Layout l;
  for(auto &w:l.width)w=1+rng()%20;
  textCount=37;
  listed=true;
  int actions[]={41,40,42,58,59,75,78,79,80,81,82};
  for(int i=0;i<100000;i++){
    menuKey(actions[rng()%11]);
    assert(page>=0&&page<=DeletePage&&textRow>=0&&textRow<textCount&&selection>=0&&selection<9);
    for(int j=0;j<6;j++)assert(settings[j]<counts[j]);
    for(auto &b:packet)b=rng();
    packet[1]=0;
    int before=keys;
    size_t n=rng()%16;
    report(packet,n);
    if(n!=8)assert(keys==before);
    assert(keys-before<=6);
    if(i%500==0)e=Editor{};
    int code=rng()%85;
    int mods=rng()%4;
    std::string old=e.body,cut=e.body.substr(e.from(),e.to()-e.from());
    size_t from=e.from(),to=e.to();
    bool changed=e.key(code,mods);
    assert(changed||e.body==old);
    if(changed&&from!=to){ // Whatever was typed or pasted took the place of the selection.
      assert(e.pos>=from&&!old.compare(0,from,e.body,0,from));
      size_t tail=old.size()-to;
      assert(e.body.size()>=from+tail&&!old.compare(to,tail,e.body,e.body.size()-tail,tail));
    }
    if(code==27&&mods&1&&from!=to)assert(changed&&Editor::clipboard==cut);
    assert(!changed||!e.selected());
    int words=e.words;
    e.recount();
    assert(e.words==words);
    assert(e.to()<=e.body.size());
    l.stride=19+4*(rng()%3)+5*(rng()%2);
    if(code==81||code==82)e.hold(mods&2);
    if(code==81||code==82)e.pos=l.vertical(e.body,e.pos,code==82);
    assert(e.pos<=e.body.size());
    int height=i%3==0?284:i%3==1?260:232;
    auto line=l.top(e.body,e.pos,height);
    assert(line<=e.pos);
    for(int j=0;j<height/l.stride;j++)line=l.next(e.body,line);
    assert(line>e.pos);
    adc=rng()%3101;
    readBattery();
    assert(bars>=-1&&bars<=4);
  }
  assert(dropped);
  e.body.assign(65536,'\n');e.pos=e.body.size();
  assert(!e.key(4,0));
  assert(l.vertical(e.body,e.pos,true)==65535);
  printf("100000 randomized rounds passed\n");
  return !unique;
}
