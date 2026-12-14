#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <sys/resource.h>
#include <vector>
using namespace std;
using U = uint32_t;
using V = vector<U>;
using Clock = chrono::steady_clock;
extern void bridge(V &);
constexpr U N = 16384;
U expensive(U x, U seed) {
  x += seed;
  for (int j = 0; j < 6; j++)
    x = (x ^ (x >> 13)) * 2654435761u;
  return x & 65535;
}
U cheap(U x) { return (x * 17) & 255; }
struct Contract {
  U bits;
  size_t budget;
  bool accepts(U cell, U residual) const {
    return bits == 32 && cell < N && residual <= 65535;
  }
  bool table() const { return accepts(0, 0) && budget >= N * sizeof(U); }
};
struct Tick {
  V changes, requests;
};
struct Problem {
  U seed;
  int family;
  V initial;
  array<Tick, 12> ticks;
  U queries = 0, updates = 0;
  Problem(int id, int f) : seed(100 * id + f), family(f), initial(N) {
    mt19937 gen(seed);
    for (auto &x : initial)
      x = f == 5 ? 0 : gen() % (f == 6 ? 256 : 8);
    for (U t = 0; t < 12; t++) {
      U q = f % 2 ? 8192 : 256, u = f % 4 >= 2 ? 1024 : 8;
      if (f == 4)
        q = t % 2 ? 8192 : 128;
      if (f == 5)
        q = 32;
      if (f == 7)
        q = t ? 64 : 32768;
      if (f == 8 || f == 9)
        q = f == 8 ? 800 : 2800;
      if (f >= 10) {
        u = t % 3 ? 16 : 768;
        q = (f == 10   ? t >= 6
             : f == 11 ? t < 6
             : f == 12 ? t % 3 == 0
                       : t % 4 < 2)
                ? 6144
                : 384;
      }
      queries += q;
      updates += u;
      for (U j = 0; j < u; j++)
        ticks[t].changes.push_back(gen() % N);
      for (U j = 0; j < q; j++) {
        U x = gen() % N;
        if (id >= 103 && f < 4)
          x = (x % 512 + t * 977) % N;
        if (f == 12)
          x = (N - 1 - ((j * 37 + t * 13) % N));
        if (f == 13)
          x = ((j & 1) * 8192 + j % 1024 + t * 71) % N;
        ticks[t].requests.push_back(x);
      }
    }
  }
};
// Separate arithmetic and state implementation, including explicit modulo 2^32.
V reference(const Problem &p) {
  V terrain(N), out;
  for (U i = 0; i < N; i++) {
    uint64_t z = i + p.seed;
    for (int k = 6; k; k--)
      z = ((z ^ (z / 8192)) * 2654435761ull) % 4294967296ull;
    terrain[i] = z % 65536 + (17 * i) % 256 + p.initial[i];
  }
  array<U, 256> a{}, b{};
  U t = 0;
  for (auto &frame : p.ticks) {
    for (U x : frame.changes)
      terrain[x]++;
    for (U j = 0; j < 256; j++)
      b[j] = (a[j] + a[(j + 1) % 256] + j + t) % N;
    a = b;
    for (U x : frame.requests)
      out.push_back(terrain[(x + a[x % 256]) % N] + a[(x + 1) % 256]);
    ++t;
  }
  return out;
}
using Bytes = vector<uint8_t>;
Bytes encode(const V &r, U seed) {
  Bytes b{'D', 5};
  b.reserve(6 + 2 * N);
  for (int i = 0; i < 4; i++)
    b.push_back(seed >> (8 * i));
  for (U x : r) {
    if (x > 65535)
      throw 1;
    b.push_back(x);
    b.push_back(x >> 8);
  }
  return b;
}
bool decode(const Bytes &b, V &d) {
  if (b.size() != 6 + 2 * N || b[0] != 'D' || b[1] != 5)
    return false;
  U seed = 0;
  for (int i = 0; i < 4; i++)
    seed |= U(b[i + 2]) << (8 * i);
  d.resize(N);
  for (U i = 0; i < N; i++)
    d[i] = expensive(i, seed) + cheap(i) + b[6 + i * 2] + 256 * b[7 + i * 2];
  return true;
}
U recursive(U x, int depth) {
  if (depth < 0 || depth > 8)
    throw 1;
  return depth ? (x & 1) + 2 * recursive(x >> 1, depth - 1) : x;
}
struct Result {
  long conversion = 0;
  int switches = 0, rollback = 0;
  double entropy = 0;
  U distinct = 0;
  char selected = 'P';
  size_t bytes = 0;
};
struct Policy {
  string trained;
  char choose(U q, U u, Contract c) const {
    if (!c.table())
      return 'P';
    return trained[(q >= 1500) + 2 * (u >= 128)];
  }
};
Result run(const Problem &p, int id, char mode, bool batch,
           const Policy &policy, const V &ref) {
  Result stats;
  Contract contract{32, 65536};
  if (id == 99) {
    if (contract.accepts(N, 0) || contract.accepts(0, 65536) ||
        Contract{16, 65536}.accepts(0, 1) || !contract.accepts(N - 1, 65535))
      throw 1;
  }
  if (id == 102)
    contract = p.family ? Contract{32, 1024} : Contract{16, 65536};
  V r = p.initial, table, out;
  out.reserve(p.queries);
  if (id == 96) {
    array<U, 256> hist{};
    for (U x : r)
      hist[x & 255]++;
    for (U count : hist)
      if (count) {
        double f = double(count) / N;
        stats.entropy -= f * log2(f);
        stats.distinct++;
      }
  }
  if (id == 100) {
    auto start = Clock::now();
    V dense(N), res(N), restored;
    for (U i = 0; i < N; i++) {
      dense[i] = expensive(i, p.seed) + cheap(i) + r[i];
      res[i] = dense[i] - expensive(i, p.seed) - cheap(i);
    }
    auto b = encode(res, p.seed);
    if (!decode(b, restored) || restored != dense)
      throw 1;
    b.pop_back();
    if (decode(b, restored))
      throw 1;
    stats.conversion = (Clock::now() - start).count();
  }
  int depth = mode == 'R' ? 1 : mode == 'T' ? 4 : 0;
  if (id == 106) {
    try {
      recursive(1, 9);
      throw 2;
    } catch (int err) {
      if (err != 1)
        throw;
    }
  }
  char current = 'P';
  auto change = [&](char next, bool fault) {
    V tmp;
    if (next != 'P') {
      tmp.resize(N);
      for (U i = 0; i < N; i++)
        tmp[i] = expensive(i, p.seed) + (next == 'H' ? 0 : cheap(i)) +
                 (next == 'D' ? r[i] : 0);
    }
    if (fault) {
      stats.rollback++;
      return;
    }
    table.swap(tmp);
    current = next;
  };
  char fixed = mode == 'A' ? (p.queries > N ? 'D' : 'P')
               : mode == 'S'
                   ? policy.choose(p.queries / 12, p.updates / 12, contract)
               : (depth || mode == 'B') ? 'H'
                       : mode;
  if (id == 102 && mode == 'S' && fixed != 'P')
    throw 1;
  if (mode != 'W')
    change(fixed, false);
  array<U, 256> a{}, b{};
  char previous = '?';
  U t = 0;
  for (auto &frame : p.ticks) {
    if (mode == 'W') {
      char wanted =
          policy.choose(frame.requests.size(), frame.changes.size(), contract);
      if (id == 104 && t == 0)
        change('D', true);
      if (wanted == previous && wanted != current && stats.switches < 2) {
        change(wanted, false);
        stats.switches++;
      }
      previous = wanted;
    }
    auto update = [&](U x, U n) {
      r[x] += n;
      if (current == 'D')
        table[x] += n;
    };
    if (batch) {
      V delta(N);
      for (U x : frame.changes)
        delta[x]++;
      for (U i = 0; i < N; i++)
        update(i, delta[i]);
    } else
      for (U x : frame.changes)
        update(x, 1);
    for (U i = 0; i < 256; i++)
      b[i] = (a[i] + a[(i + 1) & 255] + i + t) & (N - 1);
    a.swap(b);
    auto observe = [&](auto value) {
      for (U x : frame.requests)
        out.push_back(value((x + a[x & 255]) & (N - 1)) + a[(x + 1) & 255]);
    };
    if (current == 'D')
      observe([&](U x) { return table[x]; });
    else if (current == 'P')
      observe([&](U x) { return expensive(x, p.seed) + cheap(x) + r[x]; });
    else if (current == 'C')
      observe([&](U x) { return table[x] + r[x]; });
    else if (depth)
      observe(
          [&](U x) { return table[x] + cheap(x) + recursive(r[x], depth); });
    else
      observe([&](U x) { return table[x] + cheap(x) + r[x]; });
    ++t;
  }
  if (mode == 'B')
    bridge(out);
  auto wire = encode(r, p.seed);
  asm volatile("" : : "r"(wire.data()) : "memory");
  stats.bytes = wire.size();
  stats.selected = current;
  if (out != ref)
    throw 1;
  return stats;
}
#ifndef DREM_INPUT_AUDIT
int main(int argc, char **argv) {
  if (argc != 4)
    return 2;
  int id = stoi(argv[1]), f = stoi(argv[2]);
  Problem p(id, f);
  Policy policy{argv[3]};
  if (policy.trained.size() != 4 ||
      policy.trained.find_first_not_of("DPCH") != string::npos)
    return 2;
  V ref = reference(p);
  string modes = "DPCAH";
  if (id >= 102)
    modes += "S";
  if (id == 104 || id >= 108)
    modes += "W";
  if (id == 106)
    modes += "RT";
  if (id == 107)
    modes += "B";
  vector<pair<char, int>> order;
  for (char m : modes)
    for (int j = 0; j <= (id >= 109); j++)
      order.emplace_back(m, j);
  mt19937 gen(p.seed + 99000);
  cout << "round,mode,ns,rssKiB,bytes,queries,updates,entropy,distinct,"
          "translation_ns,selected,switches,rollback\n";
  for (int rep = 0; rep <= 21; rep++) {
    shuffle(order.begin(), order.end(), gen);
    for (auto [m, b] : order) {
      auto start = Clock::now();
      auto s = run(p, id, m, b, policy, ref);
      auto ns = chrono::duration_cast<chrono::nanoseconds>(Clock::now() - start)
                    .count();
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << rep << ',' << m << b << ',' << ns << ',' << u.ru_maxrss << ','
           << s.bytes << ',' << p.queries << ',' << p.updates << ','
           << s.entropy << ',' << s.distinct << ',' << s.conversion << ','
           << s.selected << ',' << s.switches << ',' << s.rollback << '\n';
    }
  }
}
#endif
