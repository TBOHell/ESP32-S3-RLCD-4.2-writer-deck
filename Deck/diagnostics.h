#pragma once
// Run only on request before keyboard startup. Never uses the real draft.
void benchmarkLayout(){
  Layout test=layout;
  test.invalidate();
  std::string text;
  text.reserve(65536);
  while(text.size()<65000)text+="a short line of prose for a writing test. ";
  text.resize(65000);
  size_t totals[2]{};
  uint32_t elapsed[2]{};
  for(int cached=0;cached<=1;cached++){
    text.resize(65000);
    if(cached)test.cachedTop(text,text.size());
    uint32_t start=micros();
    for(int i=0;i<100;i++){
      size_t pos=text.size();
      text.push_back(i%9?'a':' ');
      if(cached)test.invalidate(pos);
      totals[cached]+=cached?test.cachedTop(text,pos+1):test.top(text,pos+1);
    }
    elapsed[cached]=micros()-start;
    delay(1);
  }
  diagnostics.printf("Layout 100 appends, 65000 bytes | full %lu us | cached %lu us | match %d\n",
    (unsigned long)elapsed[0],(unsigned long)elapsed[1],totals[0]==totals[1]);
}

void testUnicode(){
  Editor example;
  example.insert('e');example.insert(0x301);example.insert(0x1f30e);
  example.key(42,0);
  bool ok=example.body=="e\xcc\x81"&&example.pos==3;
  example.key(42,0);
  int coverage=0;
  const uint16_t sample[]={0xe9,0xef,0x2018,0x2019,0x201c,0x201d,0x2014,0x2026};
  for(auto& family:fonts)for(auto font:family){
    screen->setFont(font);
    for(auto cp:sample)coverage+=unicodeWidth(cp)>0;
  }
  setType();
  diagnostics.printf("UTF-8 edit %d | accents and punctuation %d/48 | supplementary fallback %d\n",
    ok&&example.body.empty(),coverage,unicodeWidth(0x1f30e)==0);
}
