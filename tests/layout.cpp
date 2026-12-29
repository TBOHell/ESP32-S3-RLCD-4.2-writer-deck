#include "../Deck/layout.h"
#include <cassert>
int main(){
  Layout l;
  for(auto &w:l.width)w=40;
  assert(l.next("one two three",0)==8);
  assert(l.next("abcdefghijk",0)==9);
  assert(l.next("a\n",0)==2);
  assert(l.vertical("abc\nd",2,false)==5);
  assert(l.vertical("abc\nd",5,true)==1);
  assert(l.top(std::string(20,'\n'),20)==10);
  assert(l.top("",0)==0);
}
