#include "observation.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <sys/resource.h>
using namespace std;
using Clock = chrono::steady_clock;
void check(bool ok) {
  if (!ok)
    throw runtime_error("114 contract failure");
}
long elapsed(Clock::time_point t) {
  return chrono::duration_cast<chrono::nanoseconds>(Clock::now() - t).count();
}
struct Frame {
  V changes, requests;
};
struct Trace {
  U seed;
  V base = V(N), answers = V(2048), end = V(N);
  array<Frame, 8> frames;
  explicit Trace(istream &in) {
    auto read = [&](U &x) {
      check(bool(in.read(reinterpret_cast<char *>(&x), 4)));
    };
    read(seed);
    for (U &x : base) {
      read(x);
      check(x <= 255);
    }
    size_t count = 0;
    for (auto &f : frames) {
      for (auto v : {&f.changes, &f.requests}) {
        U n;
        read(n);
        check(n <= 2048);
        v->resize(n);
        for (U &x : *v) {
          read(x);
          check(x < N);
        }
      }
      count += f.requests.size();
    }
    check(count == answers.size());
    for (U &x : answers)
      read(x);
    for (U &x : end)
      read(x);
  }
};
struct Stats {
  long observe = 0;
  U misses = 0, evictions = 0, evals = 0, bytes = 0, slots = 0, aux = 0;
};
Stats trial(const vector<Trace> &traces, const string &mode) {
  Stats stats;
  const char m = mode[0];
  auto fn = (mode[1] == 'a' ? dispatch_a : dispatch_s)(m);
  for (auto &p : traces) {
    State s{};
    s.seed = p.seed;
    V out(2048), res = p.base;
    if (m == 'M')
      s.values.assign(N, 65536);
    else if (m == 'D') {
      s.values.resize(N);
      for (U x = 0; x < N; x++)
        s.values[x] = mix(x, p.seed);
      s.evals = N;
    } else if (m != 'P') {
      s.values.resize(1024);
      s.tags.assign(m == 'Q' ? 1024 : 64, UINT32_MAX);
      if (m != 'E' && m != 'Q')
        s.masks.resize(64);
    }
    stats.slots = s.values.size();
    stats.aux =
        4 * (s.values.capacity() + s.tags.capacity()) + 2 * s.masks.capacity();
    array<U, 256> a{}, b{};
    U tick = 0, offset = 0;
    for (auto &f : p.frames) {
      for (U x : f.changes)
        res[x]++;
      for (U i = 0; i < 256; i++)
        b[i] = (a[i] + a[(i + 1) & 255] + i + tick) & (N - 1);
      a.swap(b);
      tick++;
      auto start = Clock::now();
      fn(s, f.requests, res, a.data(), out.data() + offset);
      stats.observe += elapsed(start);
      offset += f.requests.size();
    }
    stats.misses += s.misses;
    stats.evictions += s.evictions;
    stats.evals += s.evals;
    vector<uint8_t> wire(6 + 2 * N);
    wire[0] = 'D';
    wire[1] = 7;
    for (int i = 0; i < 4; i++)
      wire[2 + i] = p.seed >> (8 * i);
    for (U i = 0; i < N; i++) {
      wire[6 + 2 * i] = res[i];
      wire[7 + 2 * i] = res[i] >> 8;
    }
    asm volatile("" ::"r"(wire.data()) : "memory");
    stats.bytes += wire.size();
    check(out == p.answers && wire[0] == 'D' && wire[1] == 7);
    U restored = 0;
    for (int i = 0; i < 4; i++)
      restored |= U(wire[2 + i]) << (8 * i);
    check(restored == p.seed);
    for (U i = 0; i < N; i++)
      check(p.end[i] == U(wire[6 + 2 * i]) + 256u * wire[7 + 2 * i]);
  }
  return stats;
}
int main(int argc, char **argv) {
  check(argc == 2 || argc == 3);
  ifstream in(argv[1], ios::binary);
  vector<Trace> traces;
  traces.reserve(4);
  for (int i = 0; i < 4; i++)
    traces.emplace_back(in);
  check(in.peek() == EOF);
  vector<string> modes;
  for (char b : string("as"))
    for (char m : string("PDMQEVRW")) {
      string name{m, b};
      if (argc == 2 || name == argv[2])
        modes.push_back(name);
    }
  check(!modes.empty());
  mt19937 rng(traces.front().seed);
  cout << "round,mode,ns,observe_ns,misses,evictions,evals,bytes,slots,aux,"
          "rss\n";
  for (int rep = 0; rep <= 101; rep++) {
    shuffle(modes.begin(), modes.end(), rng);
    for (auto &m : modes) {
      auto start = Clock::now();
      auto s = trial(traces, m);
      long ns = elapsed(start);
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << rep << ',' << m << ',' << ns << ',' << s.observe << ','
           << s.misses << ',' << s.evictions << ',' << s.evals << ',' << s.bytes
           << ',' << s.slots << ',' << s.aux << ',' << u.ru_maxrss << '\n';
    }
  }
}
