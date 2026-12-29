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
}
