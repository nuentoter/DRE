#define DREM_INPUT_AUDIT
#include "../epoch5/world.cpp"
#include <fstream>
#include <stdexcept>
void check(bool ok) {
  if (!ok)
    throw runtime_error("contract or pointwise failure");
}
struct Input {
  U seed, k;
  V base = V(N), answers;
  array<Tick, 8> ticks;
  U q = 0, u = 0;
  explicit Input(const char *file) {
    ifstream in(file, ios::binary);
    auto read = [&](U &x) {
      check(bool(in.read(reinterpret_cast<char *>(&x), 4)));
    };
    read(seed);
    read(k);
    check(k <= 10);
    for (auto &x : base) {
      read(x);
      check(x <= 255);
    }
    for (auto &t : ticks) {
      for (auto *v : {&t.changes, &t.requests}) {
        U count;
        read(count);
        check(count <= 16384);
        v->resize(count);
        for (auto &x : *v) {
          read(x);
          check(x < N);
        }
      }
      q += t.requests.size();
      u += t.changes.size();
    }
    check(q && u <= 65535 - 255);
    answers.resize(q);
    for (auto &x : answers)
      read(x);
    check(in.peek() == EOF);
  }
  U layer(U i) const {
    U z = i + seed;
    for (U j = 0; j < k; j++)
      z = (z ^ (z >> 13)) * 2654435761u;
    return z & 65535;
  }
};
Bytes pack(const Input &p, const V &r) {
  auto b = encode(r, p.seed);
  b[1] = 6;
  b.push_back(p.k);
  return b;
}
bool unpack(const Input &p, const Bytes &b, V &r) {
  if (b.size() != 7 + 2 * N || b[0] != 'D' || b[1] != 6 || b.back() != p.k)
    return false;
  U seed = 0;
  for (int i = 0; i < 4; i++)
    seed |= U(b[2 + i]) << (8 * i);
  if (seed != p.seed)
    return false;
  r.resize(N);
  for (U i = 0; i < N; i++)
    r[i] = b[6 + 2 * i] + 256 * b[7 + 2 * i];
  return true;
}
struct Stats {
  long conversion = 0, selection = 0;
  U switches = 0, rollback = 0, peak = 0, bytes = 0;
  double entropy = 0, local = 0;
  char selected = 'P';
};
long elapsed(Clock::time_point start) {
  return chrono::duration_cast<chrono::nanoseconds>(Clock::now() - start)
      .count();
}
bool permits(U depth, U nodes) { return depth <= 8 && nodes >= depth + 1; }
Stats trial(const Input &p, int id, char m, bool scan, const string &model) {
  Stats s;
  V r = p.base, out, table;
  out.reserve(p.q);
  if (id == 96) {
    array<int, 256> bins{};
    U matches = 0;
    for (U i = 0; i < N; i++) {
      bins[r[i]]++;
      if (i % 128)
        matches += r[i] == r[i - 1];
      if (i >= 128)
        matches += r[i] == r[i - 128];
    }
    for (auto n : bins)
      if (n) {
        double f = double(n) / N;
        s.entropy -= f * log2(f);
      }
    s.local = double(matches) / (2 * 128 * 127);
  }
  if (id == 99) {
    Contract c{32, 65536};
    check(c.accepts(0, 0) && c.accepts(N - 1, 65535) && !c.accepts(N, 0) &&
          !c.accepts(0, 65536));
    auto exact = [](double x) {
      return isfinite(x) && x >= 0 && x <= 65535 && floor(x) == x;
    };
    check(!exact(.5) && !exact(-1) && exact(65535) && !exact(INFINITY));
    volatile double large = 1e16;
    check((large + 1) - large != 1);
  }
  if (id == 100 || m == 'B') {
    auto start = Clock::now();
    V dense(N), res(N), back;
    for (U i = 0; i < N; i++) {
      dense[i] = p.layer(i) + cheap(i) + r[i];
      res[i] = dense[i] - p.layer(i) - cheap(i);
    }
    auto b = pack(p, res);
    check(unpack(p, b, back) && back == r);
    for (U i = 0; i < N; i++)
      check(p.layer(i) + cheap(i) + back[i] == dense[i]);
    r.swap(back);
    if (id == 100) {
      for (int j : {0, 1, 2, int(b.size() - 1)}) {
        b[j] ^= 1;
        check(!unpack(p, b, back));
        b[j] ^= 1;
      }
      b.pop_back();
      check(!unpack(p, b, back));
    }
    s.conversion = elapsed(start);
  }
  if (id == 106)
    check(!permits(9, 10) && !permits(6, 6) && permits(6, 7));
  char current = 'P', prev = '?';
  array<bool, N / 64> ready{};
  auto select = [&](U q, U u, Contract c) {
    auto start = Clock::now();
    char choice =
        c.table() ? model[(q >= 1024) + 2 * (u >= 128) + 4 * (p.k >= 5)] : 'P';
    s.selection += elapsed(start);
    return choice;
  };
  if (id == 102) {
    check(select(1, 1, {32, 65536}) == 'D' &&
          select(1, 1, {32, 65535}) == 'P' && select(1, 1, {31, 65536}) == 'P');
  }
  auto change = [&](char next, bool fault) {
    V tmp;
    if (next != 'P') {
      tmp.resize(N);
      if (next != 'L')
        for (U i = 0; i < N; i++)
          tmp[i] = (next == 'J' ? 0 : p.layer(i)) +
                   (next == 'H' ? 0 : cheap(i)) + (next == 'D' ? r[i] : 0);
    }
    s.peak = max(s.peak, U((table.capacity() + tmp.capacity()) * sizeof(U)));
    if (fault) {
      asm volatile("" ::"r"(tmp.data()) : "memory");
      s.rollback++;
      return;
    }
    ready.fill(false);
    table.swap(tmp);
    current = next;
  };
  bool dynamic = m == 'W' || m == 'F';
  int depth = m == 'R' ? 2 : m == 'T' ? 6 : 0;
  if (!dynamic)
    change(m == 'A'            ? (p.q > N ? 'D' : 'P')
           : m == 'S'          ? select(p.q / 8, p.u / 8, {32, 65536})
           : depth || m == 'B' ? 'H'
                               : m,
           false);
  array<U, 256> a{}, b{};
  U t = 0;
  for (auto &frame : p.ticks) {
    if (dynamic) {
      char want =
          select(frame.requests.size(), frame.changes.size(), {32, 65536});
      if (m == 'F' && t == 3)
        change('D', true);
      if (want == prev && want != current && s.switches < 2) {
        change(want, false);
        s.switches++;
      }
      prev = want;
    }
    auto update = [&](U x, U n) {
      r[x] += n;
      if (current == 'D')
        table[x] += n;
    };
    if (scan) {
      V delta(N);
      for (U x : frame.changes)
        delta[x]++;
      for (U i = 0; i < N; i++)
        update(i, delta[i]);
    } else
      for (U x : frame.changes)
        update(x, 1);
    for (U j = 0; j < 256; j++)
      b[j] = (a[j] + a[(j + 1) & 255] + j + t) & (N - 1);
    a.swap(b);
    auto observe = [&](auto value) {
      for (U x : frame.requests)
        out.push_back(value((x + a[x & 255]) & (N - 1)) + a[(x + 1) & 255]);
    };
    switch (current) {
    case 'P':
      observe([&](U x) { return p.layer(x) + cheap(x) + r[x]; });
      break;
    case 'D':
      observe([&](U x) { return table[x]; });
      break;
    case 'C':
      observe([&](U x) { return table[x] + r[x]; });
      break;
    case 'L':
      observe([&](U x) {
        U block = x / 64;
        if (!ready[block]) {
          for (U i = block * 64; i < block * 64 + 64; i++)
            table[i] = p.layer(i) + cheap(i);
          ready[block] = true;
        }
        return table[x] + r[x];
      });
      break;
    case 'J':
      observe([&](U x) { return p.layer(x) + table[x] + r[x]; });
      break;
    case 'H':
      if (depth)
        observe(
            [&](U x) { return table[x] + cheap(x) + recursive(r[x], depth); });
      else
        observe([&](U x) { return table[x] + cheap(x) + r[x]; });
      break;
    default:
      check(false);
    }
    t++;
  }
  if (m == 'B')
    bridge(out);
  auto wire = pack(p, r);
  asm volatile("" ::"r"(wire.data()) : "memory");
  s.bytes = wire.size();
  s.selected = current;
  check(out == p.answers);
  return s;
}
int main(int argc, char **argv) {
  check(argc == 4);
  int id = stoi(argv[1]);
  Input p(argv[2]);
  string model = argv[3];
  check(model.size() == 8 && model.find_first_not_of("PDLC") == string::npos);
  string modes = "PDLA";
  if (id >= 98)
    modes += "C";
  if (id == 101 || id >= 109)
    modes += "HJ";
  if (id >= 103)
    modes += "S";
  if (id == 104)
    modes += "WF";
  if (id >= 108)
    modes += "W";
  if (id == 106)
    modes += "HRT";
  if (id == 107)
    modes += "HB";
  vector<pair<char, int>> order;
  for (char m : modes)
    for (int b = 0; b <= (id >= 109); b++)
      order.emplace_back(m, b);
  mt19937 rng(p.seed + id * 133);
  cout << "round,mode,ns,rssKiB,bytes,selected,selection_ns,translation_ns,"
          "switches,rollback,table_peak,entropy,adjacent_equal\n";
  for (int n = 0; n <= 101; n++) {
    shuffle(order.begin(), order.end(), rng);
    for (auto [m, b] : order) {
      auto start = Clock::now();
      auto s = trial(p, id, m, b, model);
      auto ns = elapsed(start);
      rusage u{};
      getrusage(RUSAGE_SELF, &u);
      cout << n << ',' << m << b << ',' << ns << ',' << u.ru_maxrss << ','
           << s.bytes << ',' << s.selected << ',' << s.selection << ','
           << s.conversion << ',' << s.switches << ',' << s.rollback << ','
           << s.peak << ',' << s.entropy << ',' << s.local << '\n';
    }
  }
}
