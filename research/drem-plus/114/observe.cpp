#include "observation.hpp"
#include <stdexcept>
#define CAT_IMPL(a, b) a##b
#define CAT(a, b) CAT_IMPL(a, b)
#define NAME(f) CAT(f, SUFFIX)

template <char mode>
static inline __attribute__((always_inline)) void
observe(State &s, const V &requests, const V &res, const U *agents, U *output) {
  auto *values = s.values.data();
  auto *tags = s.tags.data();
  auto *masks = s.masks.data();
  const U seed = s.seed;
  for (U x : requests) {
    U result;
    if constexpr (mode == 'P') {
      result = mix(x, seed);
      s.evals++;
    } else if constexpr (mode == 'D')
      result = values[x];
    else if constexpr (mode == 'M') {
      if (values[x] == 65536) {
        values[x] = mix(x, seed);
        s.evals++;
        s.misses++;
      }
      result = values[x];
    } else if constexpr (mode == 'Q') {
      U j = x & 1023;
      if (tags[j] != x) {
        s.misses++;
        s.evictions += tags[j] != UINT32_MAX;
        tags[j] = x;
        values[j] = mix(x, seed);
        s.evals++;
      }
      result = values[j];
    } else {
      U block = x / 16, slot = block & 63, pos = x & 1023, bit = 1u << (x & 15);
      bool miss = tags[slot] != block;
      if (miss) {
        s.misses++;
        s.evictions += tags[slot] != UINT32_MAX;
        tags[slot] = block;
        if constexpr (mode != 'E')
          masks[slot] = 0;
      }
      if constexpr (mode == 'E' || mode == 'V') {
        bool fill = miss;
        if constexpr (mode == 'V')
          fill = (masks[slot] & bit) == 0;
        if (fill) {
          s.evals += 16;
          for (U j = 0; j < 16; j++)
            values[16 * slot + j] = mix(16 * block + j, seed);
          if constexpr (mode == 'V')
            masks[slot] = 65535;
        }
        result = values[pos];
      } else {
        if (!(masks[slot] & bit)) {
          masks[slot] |= bit;
          U fresh = mix(x, seed);
          values[pos] = fresh;
          s.evals++;
          if constexpr (mode == 'W') {
            asm volatile("" : "+m"(values[pos]));
            result = values[pos];
          } else
            result = fresh;
        } else
          result = values[pos];
      }
    }
    *output++ = result + res[x] + agents[(x + 1) & 255];
  }
}
#define EXPOSE(m, c)                                                           \
  extern "C" __attribute__((noinline)) void NAME(m)(                           \
      State & s, const V &req, const V &r, const U *a, U *out) {               \
    observe<c>(s, req, r, a, out);                                             \
  }
EXPOSE(obs_P_, 'P')
EXPOSE(obs_D_, 'D')
EXPOSE(obs_M_, 'M')
EXPOSE(obs_Q_, 'Q')
EXPOSE(obs_E_, 'E')
EXPOSE(obs_V_, 'V')
EXPOSE(obs_R_, 'R')
EXPOSE(obs_W_, 'W')
extern "C" Observe *NAME(dispatch_)(char c) {
  switch (c) {
  case 'P':
    return NAME(obs_P_);
  case 'D':
    return NAME(obs_D_);
  case 'M':
    return NAME(obs_M_);
  case 'Q':
    return NAME(obs_Q_);
  case 'E':
    return NAME(obs_E_);
  case 'V':
    return NAME(obs_V_);
  case 'R':
    return NAME(obs_R_);
  case 'W':
    return NAME(obs_W_);
  default:
    throw std::runtime_error("bad mode");
  }
}
