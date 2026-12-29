#include "../Deck/editor.h"
#include <cassert>
int main(){
  Editor e;
  e.key(11,2); e.key(12,0); e.key(30,2); e.key(40,0);
  assert(e.body=="Hi!\n");
  e.key(80,0); e.key(42,0); e.key(56,2);
  assert(e.body=="Hi?\n");
  e.key(76,0); e.key(57,0); e.key(4,0); e.key(5,32);
  assert(e.body=="Hi?Ab");
  assert(!e.key(22,1));
  while(e.key(4,0)){}
  assert(e.body.size()==65536&&e.limit);
  e.key(80,0);
  assert(!e.limit); // The warning goes with the next key.
  e.pos=0;
  assert(!e.key(42,0));

  // Shift selects, and Ctrl+X, C and V work on what is selected.
  const int X=27,C=6,V=25,Left=80,Right=79;
  Editor s;
  s.body="one two three";s.recount();
  assert(!s.key(V,1)&&!s.key(X,1)&&!s.key(C,1)&&!Editor::clipped&&s.body=="one two three"); // Nothing yet.
  for(int i=0;i<4;i++)s.key(Right,2);
  assert(s.selected()&&s.from()==0&&s.to()==4);
  assert(!s.key(C,1)&&s.selected()&&Editor::clipped&&Editor::clipboard=="one ");
  assert(s.key(X,0x10)&&s.body=="two three"&&s.pos==0&&s.words==2&&!s.selected());
  assert(!s.key(X,1)&&!s.key(C,1)&&Editor::clipboard=="one "); // An empty selection keeps it.
  s.pos=s.body.size();
  assert(s.key(V,1)&&s.key(V,1)&&s.body=="two threeone one "&&s.words==3);
  // Another text gets the same clipboard. Pasting replaces the selection.
  Editor t;
  t.body="ab\ncd";t.pos=5;t.recount();
  t.key(Left,0x20);t.key(Left,2);t.key(Left,2);
  assert(t.from()==2&&t.to()==5&&t.key(V,1)&&t.body=="abone "&&t.pos==6);
  // Left and Right leave a selection at its ends. Typing and erasing replace it whole.
  t.key(Left,2);t.key(Left,2);
  t.key(Right,0);
  assert(!t.selected()&&t.pos==6);
  t.key(Left,2);t.key(Left,2);t.key(Left,0);
  assert(!t.selected()&&t.pos==4);
  t.key(Left,2);t.key(57,0);t.key(57,0);
  assert(t.selected()&&t.key(4,0)&&t.body=="aboae ");
  t.key(Left,2);t.key(Left,2);
  assert(t.key(42,0)&&t.body=="abe ");
  t.key(Right,2);t.key(Right,2);
  assert(t.key(76,0)&&t.body=="ab"&&t.words==1);
  // Page Up selects too, and coming back to the start selects nothing.
  t.key(75,2);
  assert(t.from()==0&&t.to()==2);
  t.key(Right,2);t.key(Right,2);
  assert(!t.selected()&&t.pos==2);
  // Ctrl with Page Up or Page Down goes to the top or bottom, and Shift selects on the way.
  t.body="one\n\ntwo\nthree";t.pos=6;
  assert(!t.key(78,1)&&t.pos==t.body.size()&&!t.selected());
  assert(!t.key(75,0x10)&&t.pos==0&&!t.selected());
  t.pos=6;
  assert(!t.key(78,3)&&t.from()==6&&t.to()==t.body.size());
  assert(!t.key(75,3)&&t.from()==0&&t.to()==6);
  t.key(75,1);
  assert(!t.selected()&&t.pos==0);
  // A paste that does not fit changes nothing.
  t.body.assign(65535,'a');t.pos=0;
  assert(!t.key(V,1)&&t.limit&&t.body.size()==65535);
  // Ctrl with Alt is not one of these.
  assert(!t.key(V,0x41));
}
