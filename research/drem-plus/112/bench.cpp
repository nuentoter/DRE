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
    throw runtime_error("112 contract failure");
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
  V keys = V(N), base = V(N), answers;
  array<Frame, 8> frames;
  explicit Problem(istream &in) {
    auto read = [&](U &x) {
      check(bool(in.read(reinterpret_cast<char *>(&x), 4)));
    };
    read(seed);
    read(version);
    array<bool, N> used{};
    for (U &x : keys) {
      read(x);
      check(x < N && !used[x]);
      used[x] = true;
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
struct Stats {
  long build = 0, probe = 0, observe = 0;
  U misses = 0, evictions = 0, maps = 0, bytes = 0, estimate = 0, peak = 0;
};
struct Mode {
  string name;
  char type;
  U cap;
};
U sample(const Problem &p, char kind) {
  if (kind == 'J') {
    // Pick boundary offsets in the concatenated stream, including frame
    // boundaries.
    mt19937 rnd(p.seed);
    U transitions = 0;
    auto block = [&](U j) {
      for (auto &f : p.frames) {
        if (j < f.ids.size())
          return p.keys[f.ids[j]] / 16;
        j -= f.ids.size();
      }
      throw runtime_error("index");
    };
    for (int i = 0; i < 64; i++) {
      U j = rnd() % (p.q - 1);
      transitions += block(j) != block(j + 1);
    }
    return 1 + ((p.q - 1) * transitions + 32) / 64;
  }
  array<bool, 128> seen{};
  U count = 0;
  for (auto &f : p.frames)
    for (U i : f.ids) {
      U id = p.keys[i] / 16;
      // Odd multiplier permutes the 1024 IDs. Retain only first eighth.
      U hash = (id * 661 + p.seed * 73) & 1023;
      if (hash < 128 && !seen[hash]) {
        seen[hash] = true;
        count++;
      }
    }
  return count * 8;
}
Stats trial(const vector<Problem> &traces, const Mode &mode) {
  Stats s;
  V inverse;
  U version = UINT32_MAX;
  for (auto &p : traces) {
    V out, r = p.base, table, tags;
    out.reserve(p.q);
    char type = mode.type == 'A' ? (p.q > N ? 'D' : 'P') : mode.type;
    U cap = mode.cap;
    if (type == 'J' || type == 'C') {
      auto start = Clock::now();
      s.estimate += sample(p, type);
      s.probe += elapsed(start);
      type = 'V';
    }
    auto start = Clock::now();
    if (type == 'V' || type == 'B') {
      if (type == 'B' || version != p.version) {
        inverse.resize(N);
        for (U i = 0; i < N; i++)
          inverse[p.keys[i]] = i;
        version = p.version;
        s.maps++;
      }
      tags.assign(cap, UINT32_MAX);
      table.resize(cap * 16);
    } else if (type == 'Q') {
      tags.assign(cap * 16, UINT32_MAX);
      table.resize(cap * 16);
    } else if (type == 'M')
      table.assign(N, 65536);
    else if (type == 'D') {
      table.resize(N);
      for (U i = 0; i < N; i++)
        table[i] = p.mix(i);
    }
    s.build += elapsed(start);
    s.peak = max(s.peak,
                 U((inverse.capacity() + tags.capacity() + table.capacity()) *
                   sizeof(U)));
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
      switch (type) {
      case 'D':
        observe([&](U x) { return table[x]; });
        break;
      case 'P':
        observe([&](U x) { return p.mix(x); });
        break;
      case 'M':
        observe([&](U x) {
          if (table[x] == 65536) {
            table[x] = p.mix(x);
            s.misses++;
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
          }
          return table[slot];
        });
        break;
      case 'V':
      case 'B':
        observe([&](U x) {
          U k = p.keys[x], block = k / 16, slot = block & (cap - 1);
          if (tags[slot] != block) {
            s.misses++;
            s.evictions += tags[slot] != UINT32_MAX;
            tags[slot] = block;
            for (U j = 0; j < 16; j++)
              table[16 * slot + j] = p.mix(inverse[16 * block + j]);
          }
          return table[16 * slot + k % 16];
        });
        break;
      default:
        check(false);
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
    check(traces[i].version == i / 2);
    if (i)
      check((traces[i].keys == traces[i - 1].keys) ==
            (traces[i].version == traces[i - 1].version));
  }
  check(in.peek() == EOF);
  vector<Mode> modes;
  for (char m : string("PDMAJC"))
    modes.push_back({string(1, m), m, 1024});
  for (U cap : {32, 128, 1024})
    for (char m : string("BVQ"))
      if (m != 'Q' || cap != 1024)
        modes.push_back({m + to_string(cap), m, cap});
  mt19937 rng(traces[0].seed + traces[0].q);
  cout << "round,mode,ns,build_ns,probe_ns,observe_ns,misses,evictions,maps,"
          "estimate,bytes,cache_bytes,rss\n";
  for (int rep = 0; rep <= 101; rep++) {
    shuffle(modes.begin(), modes.end(), rng);
    for (auto &m : modes) {
      auto start = Clock::now();
      auto s = trial(traces, m);
      long ns = elapsed(start);
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << rep << ',' << m.name << ',' << ns << ',' << s.build << ','
           << s.probe << ',' << s.observe << ',' << s.misses << ','
           << s.evictions << ',' << s.maps << ',' << s.estimate << ','
           << s.bytes << ',' << s.peak << ',' << u.ru_maxrss << '\n';
    }
  }
}
