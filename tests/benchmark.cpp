// Native comparison of viewport lookup during typing, excluding display and I/O.
#include "../Deck/layout.h"
#include <chrono>
#include <cstdio>
#include <cassert>
using Clock=std::chrono::steady_clock;
long long run(bool cached,int n,size_t& checksum){
  Layout layout;
  for(auto& w:layout.width)w=8;
  std::string text;
  text.reserve(65536);
  while((int)text.size()<n)text+="a short line of prose for a writing test. ";
  text.resize(n);
  if(cached)layout.cachedTop(text,n);
  auto start=Clock::now();
  for(int i=0;i<1000;i++){
    size_t pos=n+i%256;
    text.resize(pos);
    text.push_back(i%9?'a':' ');
    if(cached)layout.invalidate(pos);
    checksum+=cached?layout.cachedTop(text,pos+1):layout.top(text,pos+1);
  }
  return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now()-start).count();
}
int main(){
  for(int n:{1024,16384,65000}){
    size_t a=0,b=0;
    auto full=run(false,n,a);
    auto cached=run(true,n,b);
    assert(a==b);
    printf("%d starting bytes, 1000 lookups, full %lld us, cached %lld us\n",n,full,cached);
  }
}
