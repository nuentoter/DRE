#pragma once
#include <cstdint>
#include <vector>
using U = std::uint32_t;
using V = std::vector<U>;
constexpr U N = 16384;
inline U mix(U x, U seed) {
  x += seed;
  for (int i = 0; i < 10; i++)
    x = (x ^ (x >> 13)) * 2654435761u;
  return x & 65535;
}
struct State {
  U seed, misses = 0, evictions = 0, evals = 0;
  V values, tags;
  std::vector<std::uint16_t> masks;
};
using Observe = void(State &, const V &, const V &, const U *, U *);
using Dispatch = Observe *(*)(char);
extern "C" Observe *dispatch_a(char);
extern "C" Observe *dispatch_s(char);
