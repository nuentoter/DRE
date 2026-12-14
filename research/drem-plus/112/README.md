# DREM+112 · What does the cache forget?

[Protocol](protocol.md) · [Pilot](pilot/report.md) · [Freeze](freeze.md) · [Final evidence](final/report.md)

**The delay between requests changed the cost of remembering the same cells.** At 32 slots, moving the next visit behind all other blocks quadrupled fills in every pair. The set of keys, multiplicities, events and exact number of adjacent matches stayed fixed. At full residency the effect vanished. This is an established direct-mapped cache effect, measured on synthetic workloads.

Reusing the inverse for two traces saved 3.59% and 3.71% over rebuilding on both final families at full capacity. It still took 29.07% and 26.73% more time than per-cell memoization. The integrated gate failed. No block method qualified for fitting a selector at the pilot stage. No new selector was trained.

## Implementation

Python creates independent exact integer answers and a separate dictionary simulation of cache tags. Each input contains four little-endian uint32 streams. Per trace these are seed, generation, 16384 keys, 16384 residuals, eight pairs of length-prefixed changes and requests, then one answer per request. Numbers in the metadata denote synthetic inputs, independent of timing. See [generator](inputs.py), [native runner](bench.cpp) and [analysis](analyze.py).

The logical terrain and agent formulas are those of [111](../111/README.md). Each trace uses a new mixer seed. A generation lasts two traces. The second generation shifts block labels by 17 modulo 1024 and rotates lanes by 3 modulo 16. Comparing mappings in the loader checks input consistency outside timing. Inside timing V trusts generation IDs. A missed invalidation can produce an incorrect value. The separate negative controls exercise this failure. Every path emits four actual 32774-byte terrain checkpoints in memory. Neither agents nor acceleration metadata belong to the terrain checkpoint.

|Mode|Work|
|---|---|
|P, D|Evaluate directly or materialize every mixed value|
|A|Count threshold, always P for these sizes|
|M|Memoize one mixed value per logical key|
|Q32, Q128|Direct-mapped logical keys with 512 or 2048 value slots|
|B, V plus capacity|Rebuild inverse every trace or retain until generation changes, respectively|
|J, C|V1024 plus paid adjacency or distinct coverage measurement|

Q matches value slots only. Tag bytes and the additional 65536-byte inverse are charged separately in cache_bytes. Full M uses an out-of-range sentinel. A physical layout is unnecessary for the logical controls. The known synthetic permutations could instead be inverted analytically. This experiment prices a general materialized inverse. It does not establish the best possible block implementation.

## Reproduce

From research/drem-plus/112 with GCC, Linux little-endian x86-64 and Python 3.11+.

```sh
sha256sum --quiet -c SHA256SUMS
python3 analyze.py pilot --verify
python3 analyze.py final --verify
python3 test112.py
python3 run.py pilot --out /tmp/drem112-pilot
python3 analyze.py /tmp/drem112-pilot
python3 run.py final --out /tmp/drem112-final
python3 analyze.py /tmp/drem112-final
```

The recorded paths were pilot and final instead of the fresh temporary destinations. report.py writes new human-readable extracts only. Replays of observed fixtures are exposed. Each JSON input manifest has stream and multiset hashes, expected counters and schedules. Rows in CSV are raw ns with round 0 cold. In summary.json times arrays contain cold, median, p95, p99, median build, median observation and median probe ns. Counts contain misses, evictions, inverse builds, estimate and allocated cache bytes. Paired arrays are median gain %, bootstrap lower and upper bounds, p95 ratio. Probe values sum across four traces. Eviction means overwriting an occupied slot. Replacements are included in observation time. The independent simulator does not run in timed loops.

The two probes estimate different things. J extrapolates runs. Dividing by four gives it the known generator structure. C estimates distinct blocks via a bounded bitmap but scans all requests. In final data their mean absolute errors were 2076 (J), 72.5 (J/4), 9 (C) blocks per four traces. Median of fixture median probe costs was 22319 ns for J and 41418.5 ns for C. Coverage alone cannot predict replacements. No held-out timing claim beyond this machine and these distributions.

Verification passed on the archived pilot and final outputs, including all native miss and eviction counts. python3 test112.py passed short and long UBSan checks, rejected an unversioned permutation mutation and detected a deliberately stale inverse in a temporary build. Production CTests were rerun using ctest --test-dir /tmp/dv/Release --output-on-failure and the corresponding Debug path. 54/54 Release including SDL and 42/42 headless Debug. The standalone benchmark is outside CTest. No ASan, external replication or hardware performance counters.
