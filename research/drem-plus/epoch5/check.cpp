// Additional untimed cross-language check. Reuse only fixture generation and
// the vector to be audited. Build in its own translation unit.
#define DREM_INPUT_AUDIT
#include "world.cpp"
void bridge(V &) { throw 1; }
void dump(const V &v) {
  std::cout << v.size();
  for (auto x : v)
    std::cout << " " << x;
  std::cout << "\n";
}
int main() {
  Policy force{"HHHH"};
  if (force.choose(100, 1, {16, 65536}) != 'P' ||
      force.choose(100, 1, {32, 1024}) != 'P' ||
      force.choose(100, 1, {32, 65536}) != 'H')
    return 1;
  for (int f : {12, 13}) {
    Problem p(110, f);
    dump(p.initial);
    for (auto &t : p.ticks) {
      dump(t.changes);
      dump(t.requests);
    }
    dump(reference(p));
  }
}
