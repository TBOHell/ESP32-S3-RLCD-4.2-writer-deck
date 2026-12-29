#include "mock_card.h"
#include "../Deck/layout.h"
#include <random>

int main(){
  for(uint32_t cp=0;cp<=0x10ffff;++cp){
    auto encoded=utf8::encode(cp);
    if(!utf8::scalar(cp)){assert(encoded.empty());continue;}
    size_t i=0;
    assert(utf8::take(encoded,i)==cp&&i==encoded.size());
  }
  for(auto invalid:{"\xc0\x80","\xed\xa0\x80","\xf4\x90\x80\x80",
      "\xf0\x80\x80\x80","\xe0\x80\x80","\x80","\xe2","\xf0\x9f\x98","\xff","\xc2!"}){
    files[draft]=invalid;
    editor.body="kept";
    assert(!loadDraft()&&editor.body=="kept"&&files[draft]==invalid);
  }
  std::string sample="“Café” — naïve… e\u0301 🌍\t東京 Привет\r\n";
  std::string original="\xef\xbb\xbf"+std::string(508,'a')+sample;
  files[draft]=original;
  assert(loadDraft()&&bom&&crlf&&editor.words==7);
  assert(saveDraft()&&files[draft]==original);
  for(std::string unit:{"é","е","e\u0301","🇫🇷","👩🏽‍💻","👨‍👩‍👧","क्ष","한","😄"}){
    Editor e;
    e.body="a"+unit+"z";e.pos=1;
    e.key(79,0);assert(e.pos==unit.size()+1);
    e.key(80,0);assert(e.pos==1);
    assert(e.key(76,0)&&e.body=="az");
    e.body="a"+unit+"z";e.pos=unit.size()+1;
    assert(e.key(42,0)&&e.body=="az"&&e.pos==1);
  }
  Editor e;
  assert(e.key(8,64)&&e.key(45,64)&&e.key(55,64)&&e.body=="é—…");
  e.body.assign(65533,'x');e.pos=e.body.size();
  assert(!e.insert(0x1f600)&&e.limit&&e.body.size()==65533);
  assert(e.insert(0x2014)&&!e.limit&&e.pos==65536);
  assert(e.key(42,0)&&e.pos==65533);
  Layout l;
  for(auto& w:l.width)w=7;
  l.extendedWidth=[](uint32_t cp){return cp>65535?0:13;};
  assert(l.glyph("e\u0301",0).cp==0xe9);
  assert(l.glyph("👨‍👩‍👧",0).cp==utf8::invalid);
  e=Editor{};
  std::mt19937 random(289);
  uint32_t set[]={'a',' ',9,10,0xe9,0x301,0x200d,0x1f600,0x1f1ef,0x628,0x20ac,0x2026,0x1f3fb};
  for(int i=0;i<3000;i++){
    int pick=random()%20;
    if(pick<13)e.insert(set[pick]);
    else if(pick<17)e.key(pick==16?76:42,0);
    else e.key(pick==17?79:80,0);
    l.invalidate(e.changeAt);
    size_t p=0;
    while(p<e.pos)p=utf8::next(e.body,p);
    assert(p==e.pos&&utf8::valid(e.body));
    int words=e.words;e.recount();assert(e.words==words);
    assert(l.top(e.body,p)==l.cachedTop(e.body,p));
    auto target=l.vertical(e.body,p,i%2);
    p=0;while(p<target)p=utf8::next(e.body,p);
    assert(p==target);
  }
}
