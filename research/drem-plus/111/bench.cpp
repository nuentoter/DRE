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
    throw runtime_error("111 contract failure");
}
long elapsed(Clock::time_point start) {
  return chrono::duration_cast<chrono::nanoseconds>(Clock::now() - start)
      .count();
}
struct Frame {
  V changes, ids;
};
struct Problem {
  U seed, q = 0;
  V keys = V(N), base = V(N), answers;
  array<Frame, 8> frames;
  explicit Problem(const char *file) {
    ifstream in(file, ios::binary);
    auto read = [&](U &x) {
      check(bool(in.read(reinterpret_cast<char *>(&x), 4)));
    };
    read(seed);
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
    check(in.peek() == EOF);
  }
  U mix(U x) const {
    x += seed;
    for (int j = 0; j < 10; j++)
      x = (x ^ (x >> 13)) * 2654435761u;
    return x & 65535;
  }
  int votes() const {
    int good = 0;
    for (auto &f : frames)
      for (int j = 0; j < 8; j++) {
        auto b = f.ids.size() / 16 * 2 * j;
        good += keys[f.ids[b]] / 16 == keys[f.ids[b + 1]] / 16;
      }
    return good;
  }
};
struct Fit {
  array<double, 5> intercept{}, slope{};
  explicit Fit(const char *file) {
    ifstream in(file);
    for (int i = 0; i < 5; i++)
      check(bool(in >> intercept[i] >> slope[i]));
  }
  double cost(int i, U q) const { return max(1., intercept[i] + slope[i] * q); }
};
struct Stats {
  char chosen;
  long selection = 0;
  int votes = -1;
  U bytes = 0, filled = 0;
};
Stats trial(const Problem &p, const Fit &fit, int freevote, char mode) {
  Stats s{mode};
  if (mode == 'A')
    s.chosen = p.q > N ? 'D' : 'P';
  if (mode == 'K' || mode == 'S' || mode == 'U' || mode == 'O') {
    auto start = Clock::now();
    int best = 0;
    for (int i = 1; i < 4; i++)
      if (fit.cost(i, p.q) < fit.cost(best, p.q))
        best = i;
    s.chosen = "PDLM"[best];
    if (mode != 'K') {
      bool worth = fit.cost(4, p.q) <= .95 * fit.cost(best, p.q);
      if (worth || mode == 'U') {
        s.votes = mode == 'O' ? freevote : p.votes();
        if (worth && s.votes >= 32)
          s.chosen = 'L';
      }
    }
    s.selection = elapsed(start);
  }
  V r = p.base, out, table, inverse;
  out.reserve(p.q);
  if (s.chosen == 'L') {
    inverse.resize(N);
    table.resize(N);
    for (U i = 0; i < N; i++)
      inverse[p.keys[i]] = i;
  }
  if (s.chosen == 'D') {
    table.resize(N);
    for (U i = 0; i < N; i++)
      table[i] = p.mix(i);
  }
  if (s.chosen == 'M')
    table.assign(N, 65536);
  array<bool, N / 16> ready{};
  array<U, 256> a{}, b{};
  U t = 0;
  for (auto &f : p.frames) {
    for (U x : f.changes)
      r[x]++;
    for (U i = 0; i < 256; i++)
      b[i] = (a[i] + a[(i + 1) & 255] + i + t) & (N - 1);
    a.swap(b);
    t++;
    auto observe = [&](auto func) {
      for (U x : f.ids)
        out.push_back(func(x) + r[x] + a[(x + 1) & 255]);
    };
    switch (s.chosen) {
    case 'P':
      observe([&](U x) { return p.mix(x); });
      break;
    case 'D':
      observe([&](U x) { return table[x]; });
      break;
    case 'M':
      observe([&](U x) {
        if (table[x] == 65536)
          table[x] = p.mix(x);
        return table[x];
      });
      break;
    case 'L':
      observe([&](U x) {
        U k = p.keys[x], block = k / 16;
        if (!ready[block]) {
          for (U j = block * 16; j < block * 16 + 16; j++)
            table[j] = p.mix(inverse[j]);
          ready[block] = true;
          s.filled++;
        }
        return table[k];
      });
      break;
    default:
      check(false);
    }
  }
  vector<uint8_t> wire{'D', 7};
  wire.reserve(6 + 2 * N);
  for (int j = 0; j < 4; j++)
    wire.push_back(p.seed >> (8 * j));
  for (U x : r) {
    wire.push_back(x);
    wire.push_back(x >> 8);
  }
  asm volatile("" ::"r"(wire.data()) : "memory");
  s.bytes = wire.size();
  check(out == p.answers);
  return s;
}
int main(int argc, char **argv) {
  check(argc == 4);
  Problem p(argv[1]);
  Fit fit(argv[2]);
  int vote = p.votes();
  mt19937 rng(p.seed + p.q);
  string modes = string(argv[3]) == "train" ? "PDLMAKU" : "PDLMAKSUO";
  cout << "round,mode,ns,rss,choice,selection_ns,votes,bytes,blocks\n";
  for (int rep = 0; rep <= 101; rep++) {
    shuffle(modes.begin(), modes.end(), rng);
    for (char m : modes) {
      auto start = Clock::now();
      auto s = trial(p, fit, vote, m);
      long ns = elapsed(start);
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << rep << ',' << m << ',' << ns << ',' << u.ru_maxrss << ','
           << s.chosen << ',' << s.selection << ',' << s.votes << ',' << s.bytes
           << ',' << s.filled << '\n';
    }
  }
}
