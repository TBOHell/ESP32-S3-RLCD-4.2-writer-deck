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
