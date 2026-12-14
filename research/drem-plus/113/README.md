# DREM+113 · What does address translation cost?

[Protocol](protocol.md) · [Pilot](pilot/report.md) · [Freeze](freeze.md) · [Final measurements](final/report.md)

**Removing translation did not close the gap.** Eager logical blocks took 28.48% more time than per-key memoization on rotating visits and 24.30% more on mirrored visits by paired median. Both speed and tail gates failed. No method earned policy training on the pilot seeds.

Filling only requested lanes cut logical mixer evaluations by 93.75% when each block supplied one lane. The paired time saving over eager logical filling was much smaller, 23.38% or 33.33% by conflict condition (medians across final fixtures). Even with all lanes requested and exactly equal evaluation counts, the demand path saved 7.59% or 10.45% over eager filling. This implementation changes loop structure, buffering and bookkeeping together. No attribution to particular CPU instructions follows.

## How the controls work

All modes answer the same logical stream. Each of four traces has 2048 queries in eight frames. Each logical block is visited twice, with 16 requests per visit. One lane means 16 requests for one value. Sixteen lanes means one request for each. Clash 0 uses all 64 block slots without conflicts. Clash 1 uses the same number of blocks paired into 32 slots. The 64 logical block identities can differ across conflict treatments. The normalized visit sequence, request counts, updates, maps, initial state and seeds match. The separate controls cannot be taken as equal byte budgets.

|Mode|Representation|Value slots|Auxiliary array bytes|
|---|---|---:|---:|
|P, A|Direct computation and conventional threshold (always direct here)|0|0|
|D, M|Dense precomputation and full logical per-key memoization|16384|65536|
|Q|Direct-mapped individual keys|1024|8192|
|L|Eager logical blocks|1024|4352|
|R|Logical blocks with one 16-bit validity mask per slot|1024|4480|
|H|Structured forward and inverse arithmetic|1024|4352|
|B, V|Same structured permutation stored as arrays|1024|135424|
|I, J|Irregular slot, bank and lane bijections preserving conflicts|1024|135424|
|X, Y|Unrestricted random key permutation|1024|135424|

Array storage includes values, tags, optional masks and, for mapped table paths, one active forward array plus its inverse. Common stream data, scalars and allocator overhead are excluded. Process RSS includes all loaded streams, unused alternatives and possible inherited launcher peak. Forward arrays are supplied input. B, I, X construct the inverse four times. V, J, Y retain it until a generation change, two builds. All methods reset values when mixer seeds change. Physical scatter in X/Y changes the number of fills. Only B/V and I/J hold conflict equivalence fixed with H and L. The native reader validates permutations outside timing, including exhaustive structured inversion. Online version checks, inverse construction and observation are timed.

The Python reference uses unbounded integer arithmetic and explicit modular reduction. The native program uses unsigned 32-bit mixing. See [111 arithmetic and checkpoint definitions](../111/README.md). Each input is four little-endian uint32 traces containing seed, generation, three forward arrays, residuals, eight pairs of length-prefixed change and query lists and all expected words. A v7 checkpoint stores the mixer seed and final residuals, excluding agents, history and layout. All four checkpoints together produce 131096 bytes in memory per mode-round.

## Evidence and replay

From research/drem-plus/113 using Python 3.11+, GCC, little-endian Linux x86-64. Use new destinations for replay. The archived runs used pilot and final as output directories. Final inputs were released after commit 56a88a9. Reproduction cannot restore holdout independence.

```sh
sha256sum --quiet -c SHA256SUMS
python3 check_archive.py pilot final
python3 analyze.py pilot --verify
python3 analyze.py final --verify
python3 test113.py
python3 run.py pilot --out /tmp/drem113-pilot
python3 analyze.py /tmp/drem113-pilot
python3 run.py final --out /tmp/drem113-final
python3 analyze.py /tmp/drem113-final
```

Each stage includes environment, source hashes, stream manifests and raw CSVs. Round zero is cold. Other rows are 101 shuffled paired rounds with fresh state. In summary.json times arrays are cold, median, nearest-rank p95 and p99, median build and observation ns. Counts are misses, replacements, mixer evaluations, inverse builds, slots and auxiliary bytes. Pairs give median paired gain %, lower and upper 95% bootstrap bounds and p95 ratio. The first letter is the candidate. A paired comparison can have a different sign from the ratio of individual medians. report.py takes stage directories and writes fresh Markdown extracts.

No hardware counters, external replication or general conclusion about memory hierarchies. Four final seeds per family, fixed selection of fastest control before resampling. Only one block width and one explicit slot capacity. All final queries address a small working set. The threshold control is redundant with P in this regime.

Validation included 57,120 mode-rounds, 467,927,040 pointwise checks and independent counter checks. Peak reported RSS was 23076 KiB. check_archive.py also verified raw time quantiles, auxiliary capacity, stream hashes and the normalized address sequence. test113.py passed UBSan on two pilot extremes and rejected duplicate keys, a stale inverse and stale masks in isolated negative controls. No ASan. Reran ctest --test-dir /tmp/dv/Release --output-on-failure (54/54 including SDL) and ctest --test-dir /tmp/dv/Debug --output-on-failure (42/42 headless). Production CTests are separate from this standalone native program.
