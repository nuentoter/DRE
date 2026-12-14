# DREM+114 · Equal arithmetic, different schedules

[Protocol](protocol.md) · [Pilot](pilot/report.md) · [Freeze](freeze.md) · [Final](final/report.md) · [Counters](diagnostic/report.md) · [113 replay](historical/summary.json)

**Changing the build reversed the ranking of eager and demand filling.** With GCC's default optimization, demand filling saved 5.38% and 2.27% against eager filling. With tree vectorization disabled for the observation kernels, demand took 10.38% and 9.68% longer. The strongest matched conventional method was direct scalar computation. Demand lost both integrated comparisons. No policy training.

## What varied

Each matched group contains eight blocks and all sixteen lanes per block. We present lanes in ascending or independently shuffled order, visiting one block at a time or cycling through eight blocks. The gap between consecutive lanes of a block is one or eight requests, and the first-to-last span is 15 or 120. Every trial includes four independent traces of 2048 requests, two passes per trace over 64 slots, with no within-group eviction. The second pass replaces no blocks in the pilot, all blocks on affine and half on alternate. Thus E,V,R,W and Q each evaluate 4096, 8192 and 6144 mixer values per trial respectively. These counts are equal between modes within each family. First use refers to first request since installation, not a CPU latency measurement.

The [reference](inputs.py) retains the [111](../111/README.md) ten-round unsigned mixer, updates and agent arithmetic. Each little-endian uint32 input trace contains seed, residuals, eight count-prefixed change and address lists, expected words and final residuals. The driver checks every answer and decodes four actual v7 checkpoints each trial (131096 bytes total). Matched hashes include initial state, events, schedules and sorted groups. Validation checks the lane gaps, counts, masks indirectly through output, and the equality of fills and evictions. The oracle and native kernels use shared inputs and separate arithmetic.

|Mode|Work|Slots|Cache array bytes|
|---|---|---:|---:|
|P|Direct|0|0|
|D|Dense table|16384|65536|
|M|Full per-key memoization|16384|65536|
|Q|Direct-mapped per-key|1024|8192|
|E|Eager logical block|1024|4352|
|V|Eager block with per-lane validity check|1024|4480|
|R|Compute a lane on demand and consume the fresh value|1024|4480|
|W|Demand with forced memory reread on miss|1024|4480|

Suffix a means GCC -O3 with vectorization allowed, s adds -fno-tree-vectorize. Both are in one executable, share the same driver and use the same compiler target. D initialization always uses the common driver. 'Scalar' denotes the observation build only. Construction, state updates, evaluation, checks, serialization and teardown count toward total time. Observation-only time sums 32 separately timed function calls. This narrower metric excludes D construction and must not substitute for total performance.

## Code generation evidence

[Optimization report](diagnostic/a.vec) identifies both 16-lane fill loops. In [Ea](diagnostic/obs_E_a.asm), the ten mixer rounds use packed right shifts and XOR followed by repeated packed shifts, additions and subtractions for multiplication by 2654435761. The unrolled function contains 280 static pslld instructions. [Es](diagnostic/obs_E_s.asm) has a scalar loop and ten static imul instructions. Static instruction counts omit execution frequencies. [Ra](diagnostic/obs_R_a.asm) consumes the freshly computed register. [Wa](diagnostic/obs_W_a.asm) rereads the stored word. The compiler constraint also changes code layout and register use. The comparison does not identify an isolated hardware penalty.

The [prior source report](diagnostic/113.vec) marks the 113 block fill at bench.cpp line 150 as vectorized. The [exploratory comparison](historical.md) used unchanged 113 code and exposed data, disabling vectorization across the entire program. Its R advantage shrank from 7.08–12.51% to 0.05–1.06%. Three scalar intervals included zero. The 114 driver uses separate observation calls and stronger checkpoint verification. Absolute times should not be compared across the two experiments.

perf stat counted user-space events for separate processes on one pilot stream. Captured counts include loading and checking. They are descriptive, not cache-level stall attribution. See the raw .stat logs and assembly in diagnostic/. In particular the higher aggregate instructions for Ra than Ea do not establish what made an individual kernel faster. No claim of general scalar superiority follows.

## Reproduction

From research/drem-plus/114 using Linux little-endian x86-64, GCC, Python 3.11+, GNU objdump and perf for diagnostics only. Stages require fresh destinations. Historical scripts read sibling 113 files. All current test inputs are now exposed.

```sh
sha256sum --quiet -c SHA256SUMS
python3 analyze.py pilot --verify
python3 analyze.py final --verify
python3 test114.py
python3 run.py pilot --out /tmp/drem114-pilot
python3 analyze.py /tmp/drem114-pilot
python3 diagnostics.py /tmp/drem114-diagnostic
python3 historical.py /tmp/drem114-historical
python3 run.py final --out /tmp/drem114-final
python3 analyze.py /tmp/drem114-final
```

Archived paths were pilot, diagnostic, historical and final. report.py pilot diagnostic final generates new tables. Freeze 2a54b76 preceded held-out generation. Stage environment files pin source and compiler details. CSV rows identify mode, round zero (cold) or 1–101 (warm), elapsed and observation ns, counts, checkpoint bytes, slots, cache bytes and RSS KiB. JSON times arrays are cold, median, p95 and p99 ns. Comparison arrays are paired median gain %, 95% bootstrap bounds and p95 ratio. Family comparisons sum four condition times per seed-round. For a single fixture the paired bootstrap samples ranks of sorted gains, equivalent to sampling pairs for a median. Aggregates resample seeds and paired rounds. Four seeds per final family, no correction for control selection or multiplicity. Single laptop and investigator. Process RSS includes the launcher high water.

Archive verification passed for both stages. test114.py checked generated instruction signatures and all 24 counter logs, ran UBSan on three fixtures and detected corrupted output and final residuals. Production regression checks used ctest --test-dir /tmp/dv/Release --output-on-failure (54/54 including SDL) and Debug replacing Release (42/42 headless). No ASan. Final assembly excerpts omit trailing blank lines from objdump. No benchmark source or raw timings changed after freeze.
