#include "../Deck/layout.h"
#include <cassert>
int main(){
  Layout l;
  for(auto &w:l.width)w=40;
  assert(l.next("one two three",0)==8);
  assert(l.next("abcdefghijk",0)==9);
  assert(l.next("a\n",0)==2);
  // A word that fits stays, even when the space after it does not.
  assert(l.next("ab cdefgh ij",0)==10);
  assert(l.next("abcdefghi jk",0)==10);
  // Typing never throws the view back to the top, whatever the row length.
  for(int w:{5,6,7,8,9})for(int height:{232,254}){
    Layout c;
    c.margin=24;c.stride=19;
    for(auto &x:c.width)x=w;
    std::string s;
    for(int i=0;i<5000;i++){
      s+=i%6==5?' ':'a';
      c.invalidate(s.size()-1);
      assert(c.cachedTop(s,s.size(),height)==c.top(s,s.size(),height));
    }
    for(size_t p=0;p<=s.size();p+=7)assert(c.cachedTop(s,p,height)==c.top(s,p,height));
  }
  assert(l.vertical("abc\nd",2,false)==5);
  assert(l.vertical("abc\nd",5,true)==1);
  assert(l.top(std::string(20,'\n'),20)==10);
  assert(l.top("",0)==0);
}
