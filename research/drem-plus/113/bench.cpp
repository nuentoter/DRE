#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <sys/resource.h>
#include <vector>
using namespace std;
using U = uint32_t;
using V = vector<U>;
using Clock = chrono::steady_clock;
constexpr U N = 16384;
void check(bool ok) {
  if (!ok)
    throw runtime_error("113 contract failure");
}
long elapsed(Clock::time_point start) {
  return chrono::duration_cast<chrono::nanoseconds>(Clock::now() - start)
      .count();
}
struct Frame {
  V changes, ids;
};
struct Problem {
  U seed, version, q = 0;
  array<V, 3> keys{V(N), V(N), V(N)};
  V base = V(N), answers;
  array<Frame, 8> frames;
  explicit Problem(istream &in) {
    auto read = [&](U &x) {
      check(bool(in.read(reinterpret_cast<char *>(&x), 4)));
    };
    read(seed);
    read(version);
    for (auto &perm : keys) {
      array<bool, N> used{};
      for (U &x : perm) {
        read(x);
        check(x < N && !used[x]);
        used[x] = true;
      }
    }
    for (U &x : base) {
      read(x);
      check(x <= 255);
    }
    for (auto &f : frames) {
      for (auto *v : {&f.changes, &f.ids}) {
        U n;
        read(n);
        check(n <= N);
        v->resize(n);
        for (auto &x : *v) {
          read(x);
          check(x < N);
        }
      }
      check(f.ids.size() >= 16 && f.changes.size() <= 512);
      q += f.ids.size();
    }
    answers.resize(q);
    for (U &x : answers)
      read(x);
  }
  U mix(U x) const {
    x += seed;
    for (int j = 0; j < 10; j++)
      x = (x ^ (x >> 13)) * 2654435761u;
    return x & 65535;
  }
};
constexpr U cap = 64;
U forward_key(U x, U version) {
  return ((x / 16 + 37 + 113 * version) & 1023) * 16 +
         ((x + 3 + 4 * version) & 15);
}
U logical_key(U k, U version) {
  return ((k / 16 + 1024 - 37 - 113 * version) & 1023) * 16 +
         ((k + 16 - 3 - 4 * version) & 15);
}
struct Stats {
  long build = 0, observe = 0;
  U misses = 0, evictions = 0, maps = 0, bytes = 0, slots = 0, aux = 0,
    evaluations = 0;
};
Stats trial(const vector<Problem> &traces, char mode) {
  Stats s;
  V inverse;
  U version = UINT32_MAX;
  for (auto &p : traces) {
    V out, r = p.base, table, tags;
    vector<uint16_t> masks;
    out.reserve(p.q);
    char m = mode == 'A' ? (p.q > N ? 'D' : 'P') : mode;
    int index = (m == 'B' || m == 'V')   ? 0
                : (m == 'I' || m == 'J') ? 1
                : (m == 'X' || m == 'Y') ? 2
                                         : -1;
    auto start = Clock::now();
    if (index >= 0 &&
        (m == 'B' || m == 'I' || m == 'X' || version != p.version)) {
      inverse.resize(N);
      for (U i = 0; i < N; i++)
        inverse[p.keys[index][i]] = i;
      version = p.version;
      s.maps++;
    }
    if (m == 'D') {
      table.resize(N);
      for (U i = 0; i < N; i++)
        table[i] = p.mix(i);
      s.evaluations += N;
    } else if (m == 'M')
      table.assign(N, 65536);
    else if (m != 'P') {
      table.resize(cap * 16);
      tags.assign(m == 'Q' ? cap * 16 : cap, UINT32_MAX);
      if (m == 'R')
        masks.resize(cap);
    }
    s.build += elapsed(start);
    s.slots = table.size();
    s.aux = sizeof(U) * (table.capacity() + tags.capacity() +
                         inverse.capacity() + (index >= 0 ? N : 0)) +
            sizeof(uint16_t) * masks.capacity();
    start = Clock::now();
    array<U, 256> a{}, b{};
    U tick = 0;
    for (auto &f : p.frames) {
      for (U x : f.changes)
        r[x]++;
      for (U i = 0; i < 256; i++)
        b[i] = (a[i] + a[(i + 1) & 255] + i + tick) & (N - 1);
      a.swap(b);
      tick++;
      auto observe = [&](auto get) {
        for (U x : f.ids)
          out.push_back(get(x) + r[x] + a[(x + 1) & 255]);
      };
      auto fill = [&](U k, auto decode) {
        U block = k / 16, slot = block & (cap - 1);
        if (tags[slot] != block) {
          s.misses++;
          s.evictions += tags[slot] != UINT32_MAX;
          tags[slot] = block;
          s.evaluations += 16;
          for (U j = 0; j < 16; j++)
            table[16 * slot + j] = p.mix(decode(16 * block + j));
        }
        return table[k & (cap * 16 - 1)];
      };
      switch (m) {
      case 'P':
        s.evaluations += f.ids.size();
        observe([&](U x) { return p.mix(x); });
        break;
      case 'D':
        observe([&](U x) { return table[x]; });
        break;
      case 'M':
        observe([&](U x) {
          if (table[x] == 65536) {
            table[x] = p.mix(x);
            s.misses++;
            s.evaluations++;
          }
          return table[x];
        });
        break;
      case 'Q':
        observe([&](U x) {
          U slot = x & (cap * 16 - 1);
          if (tags[slot] != x) {
            s.misses++;
            s.evictions += tags[slot] != UINT32_MAX;
            tags[slot] = x;
            table[slot] = p.mix(x);
            s.evaluations++;
          }
          return table[slot];
        });
        break;
      case 'R':
        observe([&](U x) {
          U block = x / 16, slot = block & (cap - 1), pos = x & (cap * 16 - 1),
            bit = 1u << (x & 15);
          if (tags[slot] != block) {
            s.misses++;
            s.evictions += tags[slot] != UINT32_MAX;
            tags[slot] = block;
            masks[slot] = 0;
          }
          if (!(masks[slot] & bit)) {
            masks[slot] |= bit;
            table[pos] = p.mix(x);
            s.evaluations++;
          }
          return table[pos];
        });
        break;
      case 'L':
        observe([&](U x) { return fill(x, [](U y) { return y; }); });
        break;
      case 'H':
        observe([&](U x) {
          return fill(forward_key(x, p.version),
                      [&](U y) { return logical_key(y, p.version); });
        });
        break;
      default:
        check(index >= 0);
        observe([&](U x) {
          return fill(p.keys[index][x], [&](U y) { return inverse[y]; });
        });
      }
    }
    s.observe += elapsed(start);
    vector<uint8_t> wire{'D', 7};
    wire.reserve(6 + 2 * N);
    for (int j = 0; j < 4; j++)
      wire.push_back(p.seed >> (8 * j));
    for (U x : r) {
      wire.push_back(x);
      wire.push_back(x >> 8);
    }
    asm volatile("" ::"r"(wire.data()) : "memory");
    s.bytes += wire.size();
    check(out == p.answers);
  }
  return s;
}
int main(int argc, char **argv) {
  check(argc == 2);
  ifstream in(argv[1], ios::binary);
  vector<Problem> traces;
  traces.reserve(4);
  for (U i = 0; i < 4; i++) {
    traces.emplace_back(in);
    const auto &p = traces[i];
    check(p.version == i / 2);
    for (U x = 0; x < N; x++)
      check(p.keys[0][x] == forward_key(x, p.version) &&
            logical_key(p.keys[0][x], p.version) == x);
    if (i)
      for (int k = 0; k < 3; k++)
        check((p.keys[k] == traces[i - 1].keys[k]) ==
              (p.version == traces[i - 1].version));
  }
  check(in.peek() == EOF);
  string modes = "PDMAQLRHBVIJXY";
  mt19937 rng(traces[0].seed);
  cout << "round,mode,ns,build_ns,observe_ns,misses,evictions,maps,evaluations,"
          "bytes,slots,aux,rss\n";
  for (int rep = 0; rep <= 101; rep++) {
    shuffle(modes.begin(), modes.end(), rng);
    for (char m : modes) {
      auto start = Clock::now();
      auto s = trial(traces, m);
      long ns = elapsed(start);
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << rep << ',' << m << ',' << ns << ',' << s.build << ',' << s.observe
           << ',' << s.misses << ',' << s.evictions << ',' << s.maps << ','
           << s.evaluations << ',' << s.bytes << ',' << s.slots << ',' << s.aux
           << ',' << u.ru_maxrss << '\n';
    }
  }
}
