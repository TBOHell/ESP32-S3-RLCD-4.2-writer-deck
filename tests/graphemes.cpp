#include "../Deck/utf8.h"
#include <vector>
#include <sstream>
#include <iostream>
#include <cassert>
int main(){
  std::string row;
  unsigned total=0;
  while(std::getline(std::cin,row)){
    std::istringstream in(row.substr(0,row.find('#')));
    std::string token,text;
    std::vector<size_t> breaks;
    while(in>>token){
      if(token=="÷")breaks.push_back(text.size());
      else if(token!="×")text+=utf8::encode(std::stoul(token,nullptr,16));
    }
    if(text.empty())continue;
    for(size_t i=1;i<breaks.size();i++){
      if(utf8::next(text,breaks[i-1])!=breaks[i]||utf8::previous(text,breaks[i])!=breaks[i-1]){
        std::cerr<<row<<"\n";return 1;
      }
    }
    total++;
  }
  std::cout<<total<<" grapheme tests passed\n";
  assert(total>700);
}
