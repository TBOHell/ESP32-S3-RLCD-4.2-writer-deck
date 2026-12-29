#include <cassert>
#include <string>
#include "../Deck/editor.h"
#include "../Deck/layout.h"

int main() {
  Layout L;
  for (int i = 0; i < 128; ++i) L.width[i] = 100;

  assert(L.next("abcde", 0) == 3);
  assert(L.next("abcde", 3) == 6);
  assert(L.next("ab cd", 0) == 3);
  assert(L.next("ab cd", 3) == 6);
  assert(L.next("ab\ncd", 0) == 3);
  assert(L.next("ab\ncd", 3) == 6);

  std::string w = "abcdefgh";
  assert(L.vertical(w, 3, true) == 0);
  assert(L.vertical(w, 3, false) == 6);
  assert(L.vertical(w, 2, false) == 5);
  assert(L.vertical(w, 5, true) == 2);
  assert(L.vertical(w, 5, false) == 8);
  assert(L.vertical(w, 8, true) == 5);
  assert(L.vertical(w, 2, true) == 2);
  assert(L.vertical(w, 8, false) == 8);

  // Up and Down keep their column across a blank line, and at both ends.
  std::string gap = "ab\n\ncd";
  int column = -1;
  assert(L.vertical(gap, 2, false, &column) == 3);
  assert(L.vertical(gap, 3, false, &column) == 6);
  assert(L.vertical(gap, 6, false, &column) == 6);
  assert(L.vertical(gap, 6, true, &column) == 3);
  assert(L.vertical(gap, 3, true, &column) == 2 && column == 200);
  assert(L.vertical(gap, 3, false) == 4);

  std::string rows(40, 'a');
  assert(L.top(rows, 0) == 0);
  assert(L.top(rows, 10) == 0);
  assert(L.top(rows, 33) == 3);
  assert(L.top(rows, 36) == 6);
  assert(L.top(rows, 40) == 9);

  // Page Up and Page Down go to the start of a paragraph and skip blank lines.
  Editor p;
  p.body = "one\n\ntwo two\nthree\n\n";
  const size_t two = 5, three = 13, end = p.body.size();
  size_t down[] = {two, three, end, end}, up[] = {three, two, 0, 0};
  for (size_t at : down) assert(!p.key(78, 0) && p.pos == at);
  for (size_t at : up) assert(!p.key(75, 0) && p.pos == at);
  p.pos = two + 4;
  assert(!p.key(75, 0) && p.pos == two);
  p.pos = 4;
  assert(!p.key(75, 0) && p.pos == 0);
  p.pos = 4;
  assert(!p.key(78, 0) && p.pos == two);
  p.body.clear();
  p.pos = 0;
  assert(!p.key(75, 0) && !p.key(78, 0) && p.pos == 0);

  // The cursor is always on the screen, with rows below it when there are any.
  Layout V = L;
  std::string page;
  for (int i = 0; i < 400; i++) page += i % 7 == 6 ? '\n' : 'a';
  for (int height : {232, 254}) {
    int visible = height / V.stride;
    for (size_t pos = 0; pos <= page.size(); pos++) {
      size_t row = V.view(page, pos, height);
      assert(row <= pos);
      int above = 0, below = 0;
      size_t at = row;
      for (size_t n; (n = V.next(page, at)) <= pos; at = n) above++;
      for (size_t n; (n = V.next(page, at)) <= page.size(); at = n) below++;
      assert(above < visible);
      assert(visible - 1 - above >= std::min(below, visible / 3));
    }
  }

  Editor e;
  assert(!e.key(42, 0));
  assert(!e.key(76, 0));
  assert(!e.key(57, 0) && e.caps);
  assert(e.key(4, 0));
  assert(e.key(4, 0x20));
  assert(e.key(30, 0x22));
  assert(e.body == "Aa!");
  assert(!e.key(4, 0x01));
  assert(e.body == "Aa!");
  assert(!e.key(57, 0) && !e.caps);
  assert(e.key(4, 0));
  assert(e.body == "Aa!a" && e.pos == 4);
  assert(!e.key(79, 0));
  assert(L.next(e.body, 0) == 3);
  assert(!e.key(80, 0) && e.pos == 3);
  assert(e.key(76, 0));
  assert(e.body == "Aa!" && e.pos == 3);
  assert(e.key(42, 0));
  assert(e.body == "Aa" && e.pos == 2);
  assert(!e.key(76, 0));
  assert(!e.key(79, 0));
  assert(!e.key(80, 0) && e.pos == 1);
  e.pos = 0;
  assert(!e.key(42, 0) && e.body == "Aa");
  assert(e.key(40, 0));
  assert(e.body == "\nAa" && e.pos == 1);
  assert(L.next(e.body, 0) == 1);
  e.pos = e.body.size();
  assert(!e.key(79, 0));
  return 0;
}
