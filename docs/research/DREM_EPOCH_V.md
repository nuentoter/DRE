# Epoch V — Mathematical Discernment (096–110)

## Phase 0 — Evidence foundation before any restart

**Implemented before restarting 096.** The first 096–110 pass remains archived screening evidence. Every previously observed family, including both final families, is exposed. No fresh trial has started.

1. From research/drem-plus run `python3 foundation/catalog.py` to verify the frozen inputs. Export the database and all 110 briefs with `python3 foundation/catalog.py --export /tmp/drem-foundation-v1` using a fresh path.
2. Before **each** iteration, read its brief with `python3 foundation/catalog.py --show 096` substituting the intended ID. Inspect the linked evidence, the previous failure and the relevant journal entries. [Historical context](../../research/drem-plus/foundation/history.tsv) covers 001–095. [Iteration requirements](../../research/drem-plus/foundation/restart.tsv) cover 096–110.
3. Record the motivating observation, uncertainty, input provenance, controls, correctness contract and falsifier in a new protocol before execution. Declare the role of every fixture. Share identical inputs across matched comparisons, keep families disjoint between training, validation and final testing, and withhold fresh final inputs until freeze.
4. Use a new run directory. Retain failures, hash sources and inputs, compare predictions with measurements, update both journals and append a new evidence version. Keep the first-pass archive and v1 manifest unchanged.

The [foundation guide](../../research/drem-plus/foundation/README.md) explains coverage and limits. Historical replay remains available for reproduction only.

## Original Epoch V plan

Prerequisite: Epoch IV (081–095) native integration and evidence review. DRE-Math+ is an experimental orchestration architecture, not a replacement for established mathematics.
Primary hypothesis: a verified selector among conventional, DREM+ and hybrid representations improves end-to-end cost over optimized conventional adaptive controls. Null: no advantage after overhead.
096 classify workloads by structure, query/update ratio, precision and resource budget.
097 benchmark optimized conventional kernels and adaptive controls.
098 benchmark DREM+ kernels on identical fixtures.
099 define typed compatibility contracts, exactness, bounds and overflow.
100 bidirectional translation; roundtrip and conversion cost.
101 hybrid expressions; compare whole-expression and partitioned evaluation.
102 detect representation boundaries and unsupported domains.
103 train a lightweight selector; held-out workload families.
104 dynamic switching with hysteresis, invalidation and rollback.
105 forecast conversion amortization; uncertainty and unseen sizes.
106 recursive hybrid representations; depth and residual limits.
107 interoperability with native DRE APIs and conventional data formats.
108 adversarial workloads, distribution shift, noise and cheap queries.
109 Genesis V: mixed irregular world, changing queries and interacting entities; ablate every component.
110 freeze implementation and independently validate; publish both journals and next prompt.
Protocol: preregister each fixture and gate; disjoint train/validation/test seeds and families; exact pointwise reference or declared error bound; actual serialized bytes, peak RSS, cold/warm p50/p95/p99 including selection, conversion, verification and invalidation. Compare optimized fixed, conventional adaptive and offline oracle. 1 GiB process budget, 60s per fixture. Integrated gate >=10% median end-to-end improvement on two preregistered mixed workloads, paired 95% CI excludes zero, no correctness violations or >10% p95 regression. Target laptop confirmation required. Retain negative outcomes, archive source/raw data and update scientific and philosophical journals. No main merge without approval.
