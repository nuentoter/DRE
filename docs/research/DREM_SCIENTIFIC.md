# DRE-Math+ — Scientific journal
## Entry 051-S — Epoch I retrospective and evidence audit (2026-12-12)
Status: 50/50 recorded pilot coverage, 0/50 formal validations. Review is of journal summaries, not a fresh execution or complete raw-data audit. Archive and rerun missing evidence before treating any result as verified. Cloud timings do not establish target laptop performance.

| Iterations | Recorded evidence and interpretation | Required follow-up |
|---|---|---|
|001,027,039,042,044|Off-grid fit error 2.43e-14 vs FFT .3475, but 279 vs .205 ms encoding; aligned spectra work; noise defeats prediction; denoising loses residuals.|Actual serialized basis and residuals; matched-error FFT and fitting baselines; amortization and unknown-frequency held-out tests.|
|002,023,028,029,030,043|Expanded binding 7–20 ms vs direct ~1 ms; derivatives accurate; shared DAG counts and 65.89% modeled polynomial cost reduction are not timing evidence.|Typed DAG, CSE/Horner/compiler baselines, exact and floating semantics, measured end-to-end costs.|
|003,024,025,026|Factor records 581635 vs 131072 bytes; phase collisions; exponent multiplication exact; XOR only; superposition equivalent.|Conversion-inclusive mixed arithmetic, complete logic only if useful, conventional vectorized baseline.|
|004,005,015–021|FFT geometry 163840 estimated bytes vs zlib 766–1952; graph errors 24.5–57.2% and 17.41–23.28%; adjacency cospectral counterexample; rigid invariance, clean SVD, packing, local curvature.|SDF/octree/mesh controls; certified landmark bounds plus exact fallback; unlabeled/chiral cases; noisy nonlinear dimension; no reference leakage.|
|006,009,013,022,032|Analytic time addressing useful; full ring history 106.16 vs 30.71 ms; exact rule queries and Fourier shift.|Sparse vs dense time queries, setup cost, nonlinear interactions and checkpoint controls.|
|007,008,010–012,045–047|Tile and residual methods match dictionary/procedural controls; tile queries 2.76 vs 1.49 ms dense; adaptive codecs ~0.9% vs tagged zlib; billion-cell periodic domain not unique information.|Strong adaptive codec/procedural baselines, irregular tiles, entropy sweep, serialized metadata, peak RSS.|
|031,033–038|Diffusion peak .6665 despite mass conservation; prescribed forces, energy drift <=3.46e-7; local cone exact; identical-frequency synchronization; predator-prey cycles.|Nonlinear localized waves vs known solitons, perturbations and stability, heterogeneous coupling, causal invalidation and invariant checks.|
|040,041,050,014|Duplicate requests reduced 48%; prefix index 800008 bytes; Genesis single timing 21.06 vs 15.92 ms; repeated ablation direct 8.851, dynamic dedup 13.526, preindexed 5.146 ms excluding setup, index 1197600 bytes.|Matched cache baseline, build and invalidation cost, duplicate-rate sweep, changing workloads and confidence intervals.|
|048,049|Affine and quadratic recovery near machine precision in supplied families.|Independent final test, ambiguity, noise, out-of-family and adversarial data, symbolic regression baseline.|

Primary hypothesis: a verified adaptive representation policy can improve total workload cost over strong fixed and conventional adaptive policies at equal fidelity. Null: no improvement after all overheads. Secondary hypotheses: factorized lazy expressions avoid expansion; certified bounds reduce exact query work; temporal addressing wins sparse queries; adaptive switching amortizes under stable workloads. These are engineering hypotheses, not new mathematics.

Pre-register fixtures and thresholds before final tests. Use disjoint training/validation/test seeds, independent references, actual serialized bytes including all metadata, peak RSS including temporary allocations, cold/warm and conversion-inclusive wall time, p50/p95/p99 and paired uncertainty, deterministic environment and raw results. Enforce 1 GiB process budget and 60 s per fixture as in Epoch I. Include failures, timeouts and fallback costs. Exact contracts require exact outputs; approximate contracts declare norms/tolerances and residuals. Compare optimized conventional implementations, not just raw enumeration. Initial candidate success gate: >=10% median end-to-end improvement with paired 95% CI excluding zero, no correctness violations, no >10% p95 regression, within memory budget, on at least two preregistered mixed workloads; report each resource tradeoff separately. Target laptop confirmation required before deployment claims. This gate is proposed, not achieved.

Journal format for future entries: iteration, hypothesis, preregistered protocol/version, environment, seeds, controls, measured results and artifact paths, uncertainty, failure analysis, decision, next test. Label analytical results, pilot measurements, formal validations and speculation separately. Never backfill missing measurements as facts.

## 051-S — Replay audit
# 051 — Replay audit
All eleven local runners recovered and executed under RLIMIT_AS 1 GiB, timeout 60 s per runner, single BLAS thread. Gate: inventory 50 IDs, successful execution and archived deterministic output comparison. Results (IDs, wall seconds, peak RSS KiB, archive comparison):

001 10.515 130408 equal
002 3.894 112800 equal
003 1.479 107816 no original JSON
004–008 2.029 149720 equal
009–013 2.378 157392 equal
015–018,020,022 1.525 131344 equal
023–029 1.225 98068 equal
031–038 1.839 97684 equal
039–045 1.546 100372 equal
046–050 1.796 110624 equal
014,019,021,030 2.343 144648 equal

003 replay matches journal counts: 65536 exact, 581635 vs 131072 bytes, phase unique 256/29487/65535/65536. Comparison recursively excludes keys containing ms, seconds, timing, p95, median; this is a coarse filter and may exclude non-timing medians. Same seeds, not independent validation. Original raw archives and replay bundle retained locally, not yet uploaded to GitHub. 051 partial: repository archival and stricter field-specific comparison pending. No Epoch I formal gates closed.

## 051.1-S / 052-S
051.1 exact recursive comparison of ten archived/replay JSON pairs found 164 differing leaves, all explicit timing fields; no non-timing differences. 003 original JSON absent; full archive upload pending. 052 pilot v1 protocol, runner and raw timings in research/drem-plus/052/. Seed 5201, 100 integer polynomials, 10000 exact direct/Horner comparisons, 100 mutations rejected, 100 zero-padding aliases interned, 98 unique nodes. Float cancellation at 1e16 rejected; finite-domain check only. Median direct 10.06677 ms, Horner 4.087474 ms, 15 repeats, 2735 serialized record bytes excluding framing, peak RSS 96652 KiB. 1 GiB virtual memory limit, 60s timeout. Correctness pilot gate passed; not full 052 (geometry and general DAG pending), no novel speed claim; conventional Horner itself is the control alternative. Timing excludes construction and conversion.

## 053–065-S — Screening batch and synthesis
# Epoch II 053–065 screening synthesis
Executed reduced batch 053–064, seed 6501, 064 seed 6502, Genesis seed 6503. Python 3.13.5 NumPy 2.3.5, single BLAS thread, 1 GiB address-space limit, 60s batch timeout, peak RSS 137776 KiB. Seven timing repeats. These are screening pilots, not full protocols.
053 factorized cosine product max error 3.0642e-14, median 1.060 vs expanded 7.273 ms; conventional direct factorization is itself baseline.
054 precompute sine table including build median .196841 vs direct 1.192133 ms for 100000 requests; exact.
055 128-node graph, 8 landmarks, no overestimate, 39.44% exact bounds, 8192 bytes; no path search timing. Established ALT technique (Goldberg/Harrelson 2005).
056 ballistic 1000 queries exact, median .004106 vs full history 2.607697 ms; no nonlinear/checkpoint control.
057 focusing NLS stationary soliton, 500 steps, relative modulus error 4.241e-7, mass error 1.157e-13; no perturbation test.
058 heterogeneous oscillators order .998894, max individual phase deviation .121324 > .01 gate: FAIL aggregate-only representation.
059 10000 queries with updates, 7180 cache hits, zero errors; no timing.
060 constant/random/repeated 4096-byte blocks exact framed sizes 27/4097/32; conventional adaptive codec.
061 distributivity 4913 bounded integer cases exact; no autonomous search, full gate unmet.
062 threshold policy matches conventional adaptive policy by construction; exact, no novelty.
063 interacting integer ring 4096 entities, irregular terrain 65536 cells, 32 ticks x 20000 queries; exact. Direct median 6.270645 ms, dedup median 40.769113 ms: FAIL performance.
064 new seed 6502, 100 and 100000 queries; exact, policy medians .001802/.224412 ms vs identical conventional control .001773/.188469 ms: FAIL 10% gate, no independent integrated validation or CI.
065 synthesis: no demonstrated advantage over strong conventional adaptive methods. Retain factorized expressions, time addressing, certified bounds, explicit fallback, dependency invalidation; reject unconditional dedup and aggregate-only identity. No new theorem. Full MIR, full protocols, target laptop, independent integrated validation, raw source/results GitHub archival remain outstanding. 051 archival partial, 052 partial. Epoch II screening complete through 065, formal validations zero.

## 066-S — Residual mathematics
066 exploratory pilot seed 6601, 128x256 synthetic shared sine plus Gaussian deviations, spreads .001/.01/.1/1. Aggregate max errors .004594975/.038724789/.458616146/4.686962628; quantized residual step .01 max errors .004594975/.004999851/.004999963/.004999625. Array bytes 67584 vs float64 262144; peak RSS 97164 KiB, 1 GiB address space and 60s timeout. Unquantized residual reconstruction max error 4.44e-16, not bit exact. No timing, framing, independent fixtures, dynamic oscillators or direct quantization baseline; no preregistration, no formal pass. Next compare direct int16 quantization (likely smaller), adaptive sparse residuals and overflow refusal.

## 067–069-S
067–069 executed screening, seed 6701, NumPy single BLAS thread, 1 GiB virtual memory, 60s timeout, peak RSS 102928 KiB. Initial run failed JSON serialization of numpy int64; corrected cast and reran. 067 shared sine plus Gaussian deviations, 128x256, step .01 int16, zlib payload plus modeled 9-byte header. Direct/residual bytes at spread .001:4772/2190; .01:25645/15770; .1:38208/33428; 1:47058/48556. All max absolute errors <=.005000001. No actual framing or overflow stress, no independent fixtures. 068 21 repeats, separate random request arrays at same sizes, direct/table test median ns: 100:2204/101891; 1000:10736/98917; 10000:105316/109383; 100000:1949381/185435. Training winner matched test winner 4/4; exact outputs. Not extrapolation or general forecast. 069 100000 requests, exact answers; build 15057803 ns, index 880000 bytes, median ns direct 84195/reuse 91766/rebuild 7225636. Reuse loses to direct even excluding build. No formal validation. Source and raw JSON local, not committed.

## 070–072-S
070–072 actual screening, seed 7001, NumPy/SciPy, single BLAS thread, 1 GiB virtual memory, 60s timeout, peak RSS 111956 KiB. 070 split-step focusing NLS 2048 samples, 1000 steps dt .005, perturbations 0/.01/.05/.1; relative modulus errors .00000303594351/.0102773812/.0500176001/.0997126674; relative mass errors <=2.466e-13. Gate .05: first two pass, last two fail. No independent solver, single seed, no alignment correction despite intended aligned metric. 071 two counterpropagating sech pulses, 1600 steps, fixed initial profile comparison .1284590617 > .1 gate; fail, positional shifts confound identity. 072 32x32 random positive weighted grid, four corner landmarks, 100 queries, same heap search with zero or landmark heuristic, zero cost mismatches, expanded 55190/8258, search seconds .074426955/.012100353, index 32768 bytes. Index construction and heuristic preparation excluded, no geometric A* control, no explicit all-pairs bound verification (triangle inequality establishes admissibility on this undirected graph). Established ALT, no novel algorithm. No formal validation. Local source/results retained; not yet committed.

## 073–080-S — Epoch III closure
# 073–080 Epoch III screening closure
Executed Python and C++17 (-O3) runners, seed 7301, one BLAS thread, 1 GiB address space, 60s per runner. Python peak RSS 98316 KiB; native timed command peak RSS 2032 KiB. Protocol written before execution locally. 073 16 groups x32 entities x256 integer samples, exact residual reconstruction, direct zlib 165557 bytes vs hierarchical 51030 including modeled 8-byte framing; supplied hierarchy, no actual serialized decoder or matched predictive control. 074 10002 int32-range values including extremes, int64 delta/cumsum exact, 40008 vs 80016 bytes, storage loses. 075 90 constant/random/ramp blocks, actual tagged raw/zlib exact, max overhead 1 byte per block; no timing. 076 bounded +/* grammar over 0,1,2,x, canonical polynomial enumeration 10 then 56 unique expressions, discovered ((1+x)*(1+x)), exact target coefficients (1,2,1); target supplied, sample-fitting stage omitted, no novelty. 077 C++ 200000 degree-five polynomial evaluations, 11 repeats, direct median .529165 ms vs Horner .453452 ms, checksums equal; checksum not pointwise verification, compiler may optimize, no novel algorithm. 078 adaptive tagged bytes 133200 vs fixed raw 368730 and zlib 133530, exact, .247% savings vs best fixed; conventional adaptive baseline identical. 079 native interacting integer ring 4096 entities, 65536 periodic terrain cells, 32 ticks, 11 repeats, construction included, dense median .299304 ms vs tile .208740 ms, checksums equal, 30.26% reduction; periodic terrain supplied, checksum not pointwise verification, no irregular terrain, no strong procedural control or independent integrated validation. 080 synthesis: 15/15 Epoch III screening coverage, no full formal validation. Native prototype not general MIR or production DRE. Preserve failures, test matched predictive codecs, pointwise verification, expensive-query crossover, alignment-aware soliton tests, irregular worlds and independent target hardware. Raw source/results retained locally, not uploaded in this commit.

## 081-S
081 partial native evidence audit: GCC 14.2.0 C++17 -O3 -Wall -Wextra -Werror and separate -O1 UBSan, 1 GiB virtual memory, 60s per run. Both pointwise checks returned 41 polynomial inputs and 131072 terrain observations, zero mismatches; no UBSan diagnostics. Shared state evolution is not independently verified. Replay 077 direct .45249 ms vs Horner .471127 ms (previous advantage reversed); 079 dense .311771 ms vs tile .210852 ms (32.37% reduction). No timing gate or independent workload. Local evidence archive partial, excludes original 001–003; full archival and target laptop pending.

## 082–095-S
# 082–095 screening closure
Executed native C++17 -O3 -Wall -Wextra -Werror, 1 GiB virtual memory, 60s timeout, peak RSS 2940 KiB. Protocol written locally before run. 082/086 201 bounded integer polynomial identities; 083 4096 trivial group residual roundtrips; 085 1024 elementary scalar bound checks (not navigation); 088 100 versioned-cache checks. 084/087/090 native terrain interface with periodic tile and dense override array, conditional update scan. 089 training measurements only, no implemented selector. 091–094 factorial two-mode ablation, 4096 entities, 65536 terrain cells, 32 ticks, 65536 queries/run, 32 or 2048 updates/tick, 11 repeats per configuration, construction included. No interacting dynamics, true sparse list, factorized DAG, serialized codec or integrated navigation. 095 seeds 95,96 same workload family. All 264 runs pointwise match dense reference (17,301,504 observations); reference shares update implementation. Median ms by seed/update, modes dense/implicit/conditional/both:
81/32 .564416/.443387/.598897/.383558
81/2048 .49226/.459942/.841897/.821557
95/32 .347675/.305142/.36475/.35756
95/2048 .458599/.450958/.880504/.841216
96/32 .296929/.306714/.36442/.354285
96/2048 .492209/.436216/.83101/.81719
Training combined wins low density but loses both held-out low-density cases vs best fixed. Implicit wins three of four held-out fixtures, >10% on two, but p95 regressions and no paired CI, no stronger adaptive control or laptop. No formal validation. Fixed benchmark order and noisy timing confound. Epoch IV screening closure only; full protocols outstanding. Source and raw results local, not committed.

## Laptop replay — 001–095
# Laptop replay — 2026-12-13
Uploaded archive runs/20261213-193441: 20 batches x3, 60/60 exit zero; summed runner wall 145.991 s, peak RSS 113540 KiB. Intel i5-520M 2 cores/4 threads, Linux 7.3.8, Python 3.14.10 GCC16.2.1; dependency version field empty. Historical screening replay, not independent validation. 001 max structured fit error 2.693e-12 all three, offgrid median fit 542.16/516.51/518.40 ms. 003 exact 65536, prime bytes581635 vs binary131072. 073 exact hierarchical 51030 vs165557 bytes. 072 run1 zero cost errors, expansions55190/8258, search .19939/.03235 s excluding index. 077 direct/Horner ms 1.05314/.720633,1.14542/.840805,1.22466/.78103; checksum only. 079 dense/tile .513056/.475218,.53622/.550077,.564826/.524507; one regression. 014 run1 direct/dedup/preindexed 16.303835/22.822149/11.863774 ms, index1197600 bytes, construction excluded. 067 forecast 4/4,3/4,4/4. 082–095 heldout implicit wins 11/12 fixture-replays; combined wins 0/12. Training light implicit reductions 23.0/23.9/22.1%. Heldout implicit reductions range -9.6 to22.0%; no formal gate. 081 zero mismatches all three. Raw archive not uploaded to GitHub; this is selected numerical review, not exhaustive leaf audit. Prioritize native factorization, certified bounds, hierarchical storage, implicit terrain conditional on workload; reject unconditional dedup/conditional scans. Epoch V should use laptop as primary target, randomized paired benchmarks and strong conventional controls.

## 096-S — Classification

[Protocol and raw data](../../research/drem-plus/096/protocol.md). The exact 128² two-layer problem with six mixing rounds separates constant and noisy residuals by low-byte entropy 0 vs 7.98924 bits and distinct symbols 1 vs 256. Query/update totals 384/96 and 3072/12288. Diagnostic passed. A histogram alone cannot identify spatial repetition. Background compilation confounds times. Next measure conventional costs.

## Epoch V measurement key

Each numbered README under research/drem-plus links protocol, shared implementation, hashes, raw CSV, RSS and percentile tables. [Methods](../../research/drem-plus/epoch5/protocol.md) and [test log](../../research/drem-plus/epoch5/validation.md). Below, positive percentages are paired median time savings. All completed timing rows passed pointwise checks. Diagnostic gates remain screens.

## 097-S — Conventional boundaries
A vs D saved 51.47% [51.22,51.99] and 52.02% [51.64,52.67] sparse. Training selected PDPD. Heavy traffic favored construction. Test new seeds.

## 098-S — Procedural boundaries
P vs D saved 52.06/51.99% sparse and lost 65.23/56.60% heavy. Crossover supported. P is also a strong conventional procedural evaluator. Isolate identity next.

## 099-S — Identity
Three negative contract cases and one upper endpoint passed each run. Exact unsigned domain only. No evidence for approximate rewrites. Check serialized inverse.

## 100-S — Translation
16384 cells exact, truncated frame rejected. Median timed construction, conversion and checking 401913 ns pooled over warm modes. 32774 actual bytes. This roundtrip excludes arbitrary bit corruption. Compare split evaluation.

## 101-S — Hybrid
H saved 0.63% against D sparse but lost 106.92% to P. Heavy saved 29.93% against P but lost 13.29% to D. Joint win failed. Test refusal.

## 102-S — Boundaries
S returned P in both cases, 65.05% slower than unconstrained A on heavy traffic. PPPP default makes this weak evidence for refusal. Force an otherwise eligible table in separate check. The 1 KiB budget covers extra table only.

## 103-S — Automatic selection
Versus A, gains 0.247/0.655/−0.269/−1.151% on clustered requests. Weak positive-median criterion met, no positive lower bound. Last interval [−8.258,−0.190]. Same decisions as A here. Test switching.

## 104-S — Switching
Alternating and rising traces committed 0 and 1 switches with one simulated rollback each. W lost 54.51/35.66% against A. Includes deliberately discarded construction. Churn bounded, economy unsupported. Test conversion predictions.

## 105-S — Amortization
097 H minus D medians positive in bins 0,1,3. Predict losses for 800,2800,8192 requests/tick respectively. Observed H losses 4.09/4.68/10.50%. Two unseen sizes correct plus one repeated size. Always predicting loss ties the model. No established crossover forecast. Test deeper partitions.

## 106-S — Recursion
Depths 1 and 4 exact, 9 refused. Costs rose 13.72/15.40% vs H, unchanged 32774-byte checkpoint. This is a narrow nested bit decomposition. Check a native interface.

## 107-S — Interoperability
Initial B double addition failed before timing. Corrected B preserves 98304 words, costs 38.32% [33.04,51.96] extra vs H. No display or production change. Stress selection.

## 108-S — Adversarial
S vs A on alternating, cheap, noisy and burst traffic gave 0.825/−0.595/−0.128/−1.553%. Worst observed paired median penalty below 10%, no worst-case guarantee. Cheap fixture reduces queries, retains mixing kernel. Test joint controls.

## 109-S — Genesis V
A0 fastest conventional and fixed-policy oracle both times. S0 rising/falling medians 580387/677520 ns vs 581574/671936. Paired gains 0.040% [−1.003,4.057] and 0.506% [−1.461,3.146], p95 ratios 0.840/0.970. Gate failed. H0 lost 4.43/6.16%, full delta scan H1 lost 25.74/24.15% against A0. Freeze PDPD without tuning. Validate new families.

## 110-S — Frozen validation and five-epoch synthesis

Freeze 26b5e53, model PDPD. [Paired measurements](../../research/drem-plus/110/README.md), [independent check](../../research/drem-plus/110/independent.txt). Same M 520, 7921136 KiB physical memory, GCC 16.2.1, C++17 -O3 and C++20 DRE adapter. Training on four 097 uniform conditions, validation including clustered, adversarial and rising/falling requests, first execution of reflected and braided families after freeze. Holdout seeds 11012 and 11013. Fresh state, one initial round, 21 paired rounds, shuffled order, full checkpoint and verification. Oracle and strongest conventional were identical on both.

|Family|Control median ns|S0 median ns|Paired savings, 95% interval|p95 ratio|Peak KiB|
|---|---:|---:|---:|---:|---:|
|Reflected|A0 415594|433930|−1.822% [−7.992,0.195]|1.082|13808|
|Braided|D0 590098|598330|−1.395% [−3.687,0.002]|1.023|14024|

Both missed 10% and both intervals include zero. Both p95 ratios within tolerance. No speed advantage demonstrated. W0 lost 35.74% against D0 on braided, p95 ratio 1.412. The switching cap cannot recover late construction. H0 lost 5.54/6.38% against matched controls. S0 chose dense in both, so differences include measurement variation between equivalent choices. No inference of a general selector penalty. Python independently reproduced 27648 and 39168 reference answers on the exported event streams. Across 096–110, 5214 completed mode-rounds including initial rounds, 230353024 comparisons, zero timing-run mismatches, peak reported 14052 KiB. Preserve the separate failed bridge preflight. Single investigator, shared inputs, no hardware counters, process RSS includes inherited high-water effects. Small samples make tail estimates unstable. The simulator uses synthetic modular terrain, prescribed interactions and known request counts. An autonomous predictor of future workload, arbitrary mathematical expressions, separate laboratory replication and general cost guarantees remain open.

### Evidence register by historical candidate number

Numbers follow the discovery journal. Labels below describe limited evidence. No universal principle was established.

* I, 1–7. 1 adaptive representation and 7 refusal have fixture support in 045 and 097–102. 2 deferred expansion, 3 resolution dependence, 4 time addressing and 5 archetypes have constructive examples in 002,003,006,010. 6 selective materialization has a crossover in 098. Unconditional spectral economy failed 001/004/009.
* I, 8–14. Clean dimension recovery (8), partial bounds (9), addressability (10), operation dependence (11), rewriting (12) and invariant identity (14) have bounded examples. 013 as a principle of structural sharing remains a model in experiment 029. Packing, cospectrality and finite arithmetic forbid broader identity inferences.
* I, 15–23. Behavior, invariants and locality (15–17) have model examples 031–038. Aggregate identity (18) failed 058. Progressive resolution (19), overlap (20) and indexing (21) are observable. Universal shared evaluation savings failed 014/063/069. Prediction (22) failed under noise. Cost-aware selection (23) remains useful as a question, the strong advantage failed 064/109/110.
* I, 24–31. Extensibility (24) has a narrow bridge. Logical extent (25) and ambiguity (26) have examples. Minimal explanation (27) is a preference. Transformation cost (28), complementary signatures (29) and explicit equivalence (30) have supporting cases in 014,019,052,100. Verified selection (31) established finite correctness only.
* II–III. No explicit assignment of 32 located in the journals. Preserve the gap. Individual residuals in 066 are a possible intended topic. Conditional collectivity, workload dependence and equivalence overhead (33–35) have supporting and adverse cases. Conservation versus recovery (36) is supported by 070. Placement-independent restoration (37) is untested after 071. Certified guidance (38) worked in 072 with preprocessing excluded.
* III–IV. Hierarchical individuality (39) worked with supplied grouping. Reversible expansion (40) has a counterexample to economy in 074. Bounded construction (41) rediscovered a supplied square. Retaining a verified form (42) is a conservative decision rule. Joint economy (43) requires measurement, as the combined losses in 095 and 109 show.
* V. The strongest result is a reproducible refusal to switch to H under this training rule. A bin predictor tied a constant answer. Seek sign-changing workloads before spending effort on a larger model. Keep conventional execution as default.

## Epoch V restart v2 — 096-S
[Preregistered campaign](../../research/drem-plus/restart-v2/PROTOCOL.md). Phase 0 verified at 90d0323. All subsequent v2 entries use the numbered reports in research/drem-plus/restart-v2 for raw data, bootstrap intervals, hardware, RSS and reproducible commands. Independent Python integer answers and native comparison on the M520. Prior families remain exposed. No formal promotion.

096 passed the matched histogram test. Both fields measured 3 bits. Agreement over horizontal and vertical edges was 0.972441 in bands and 0.125092 after permutation. Identical event streams. No outcome data used. A single feature separates this pair without establishing predictive value. Next cross cost and density.

## Restart 097-S
The conventional control changed with expense. At 4096 observations per tick dense vs direct lost 13.09/14.42% for one mixing round yet saved 21.30% [20.07,22.12] and 20.46% [19.64,21.30] for ten. Sparse dense evaluation lost throughout. Lazy blocks never led these uniform streams. Check matched repeated controls.

## Restart 098-S
All eight packed streams including expected answers matched 097 hashes. Dense wins repeated on the two expensive high-demand cases. C lost 4.52–186.56% against best conventional. Training selected PPPPPDPD. A failed C margin always leaves a conventional choice. Test narrow contracts before using the model on fresh streams.

## Restart 099-S
Endpoint, index overflow, residual overflow, fractional, negative and infinity probes passed. Binary64 cancellation differed at 1e16. Finite contract screening only. Test actual frames.

## Restart 100-S
16384 cells roundtripped on a 32775-byte state checkpoint. Rejected changed magic, version, seed, mixer depth and truncated length. Dense path median 833950 ns for the diagnostic including construction, inverse, negative cases and checking. Payload corruption and event history outside contract. Test both layer partitions.

## Restart 101-S
No joint winner. H saved 17.59/15.85% vs direct at high density but lost 4.87/4.34% to dense. J saved 51.59/51.50% vs dense at low density but lost 41.42/38.34% vs direct. Explicitly challenge refusal.

## Restart 102-S
Forced D accepted at 32 bits and 65536 bytes and refused at 31 bits or 65535 bytes. These are acceleration table eligibility checks. The process budget remains separate. Evaluate learned policy.

## Restart 103-S
Clustered validation S0 selected PDPD with paired gains 0.03/0.28/0.04/−0.62% against respective strongest conventional controls. Timed lookup medians 30–40 ns include clock overhead, exclude offline fitting. No consistent advantage. Check temporal changes.

## Restart 104-S
Shared first three frames led to two switches on quiet suffix and one on busy suffix. W0 cost 114.41% extra vs staying P on quiet, saved 17.27% on busy. F0 with an additional discarded D build cost 255.07% and 10.77% extra vs P. One simulated rollback per F0, peak simultaneous table allocation 131072 bytes. No stale observation. Cap bounded churn without guaranteeing economy. Lock density predictions before 105.

## Restart 105-S
Predictions frozen at bb04f38. Dense vs direct paired gains −140.408/−80.217/−25.143/+5.423% on 320/720/1600/3000 queries per tick. Both signs observed. PPPD by measured median. Learned PPDD scored 3/4, tied constant P and lost to A at 4/4. Rejected predictive advantage. The 1600 case contradicted its training bin despite a positive training interval. Check overhead of decomposition.

## Restart 106-S
Depth 2 and 6 bit decompositions added 4.266% and 3.554% paired median over flat H. Depth 9 and six nodes for depth 6 refused. Same 32775-byte checkpoint, no savings. This is a chain rather than a general expression tree. Check transport.

## Restart 107-S
24576 observations matched independent integers with sentinel residuals. B roundtrip plus framebuffer added 132.817% [130.789,134.996] against H. The combined cost includes serialization and reconstruction so it cannot be assigned entirely to the framebuffer. Test adversarial traces.

## Restart 108-S
S0 losses vs strongest conventional were 5.180/0.731/23.499/3.748%. Burst was worst by median and by individual paired penalty (73.374%). Four of four fixtures stayed conventional, one chose procedural and three dense. No invalid contract forced a fallback. The early burst selected D even though total requests were below the domain size. Test unchanged model jointly.

## Restart 109-S
Quadratic sweep and rotating hotspot both favored P0 among conventional controls. S0 vs P0 gains −1.869% [−2.662,−0.869] and −0.049% [−0.994,0.343], p95 ratios 1.072 and 0.964. Neither reaches 10%. Clean W0 lost 9.282% and 35.727%. Full scans with H took 639629/625036 median ns vs H direct 576154/561605. All 18 combinations per fixture verified. Freeze PPPPPDPD, thresholds and independent Python oracle before first release of final inputs.

## Restart 110-S — Frozen test and synthesis

[Final v2 measurements](../../research/drem-plus/restart-v2/110/README.md). Implementation, feature bins, policy PPPPPDPD, reference and thresholds frozen at d0c3ed2. Seeds 521000/521001 first generated afterward. Two new address families with 20650 requests each. Request counts rotate the same schedule used by 109 and the update schedule is shared. This tests address transfer under related demand, leaving independent demand generalization unresolved. Same researcher. Python independently computes every expected answer before native execution. Both paths consume the same event inputs.

|Address family|Control median ns|S0 median ns|Paired median saving and 95% interval|p95 ratio|
|---|---:|---:|---:|---:|
|Bit-reversed windows|P0 557285|562556|−1.044% [−1.885,0.881]|0.983|
|Interleaved lanes|A0 556930|558774|+0.164% [−1.336,0.444]|1.196|

Reject the integrated speed hypothesis again. Neither interval excludes zero. The second p95 regression exceeds 10%. A paired median ratio can differ in sign from the ratio of marginal medians. A and S both used dense there, so the tail difference cannot isolate decision overhead. W0 lost 5.33% and 34.15% relative to staying procedural. Fixed oracle P0 then D0. The oracle chooses one policy across a whole trace and cannot price arbitrary schedules of transitions.

V2 verifier regenerated the inputs and numerical reports for 31008 mode-rounds including cold runs. All 543322686 word comparisons passed, maximum process high water 17680 KiB. Repeated observations are not independent trials. UBSan exercised nine fixtures. [Scope and commands](../../research/drem-plus/restart-v2/README.md). Calibration, locality features for selection, independent replication and a general typed expression system remain open.

Across epochs I and II, spectral compression and shared requests highlighted the costs of discovery and grouping. III separated reversible encoding from economy. IV showed that combining individually useful choices can lose. V now demonstrates that changing arithmetic expense alone can reverse the benefit of construction in the tested model. The first-pass principle register still applies. Strongest new support concerns operation dependence and transformation cost (11,28,34), with counterevidence to reliable general benefit from this implementation of 23 and 31. No support for a novel mathematical law. Retain ordinary controls. A sign change alone does not show that a predictor locates it. See the [revised next question](DREM_NEXT.md#after-the-epoch-v-restart).

## 111-S — The cost of observing locality

[Protocol](../../research/drem-plus/111/protocol.md), [archive and commands](../../research/drem-plus/111/README.md), [paired results](../../research/drem-plus/111/final/paired.json). Began from 79c5277 after v2 checksums and verifier passed. Freeze 2997bfc before final release. Hypothesis that a bounded locality sample improves on the same selector without that feature failed to earn support.

Calibration on eight fixtures estimated the per-key cache M at 75644 ns fixed plus 9.80 ns/request, and even compact grouped blocks L at 127350 plus 12.06 ns/request. These are two-point total-cost fits, not isolated build measurements. The slope and intercept ordering rules out a modeled 5% block advantage for nonnegative counts. The sampling policy S refused in 32/32 validation and 32/32 final fixtures. It predicted zero incremental ns relative to K. Signed per-fixture paired median differences S minus K ranged from −2012 to +2621 ns on sawtooth and −3654 to +4264 ns on double burst. Eligibility checks still cost work. U always took the sample, while O received it free subject to the same economic gate.

The separate [forced validation analysis](../../research/drem-plus/111/sensitivity/results.md) disabled the prerequisite after calibration. Paid votes switched eight times out of 32, with penalties 36.84–177.95% relative to K. Even free votes lost 37.34–173.83% on those eight. Zero positive lower bounds. Same data as validation. This separates choice quality from measurement overhead.

On 611201 sawtooth, grouped versus shuffled changed compact votes from 56 to 1 while both filled 427 blocks. Scattered layouts filled 1023 blocks under both orders. With no eviction, filled blocks depend on the set of requested keys, whereas the vote also tracks ordering. The experiment directly exposes a mismatch between feature and cost. L additionally builds an inverse permutation while P,D,M can bypass physical layout. No general conclusion against locality-aware methods follows.

Across four independent seed values per family and 101 paired timed rounds after cold, K was the strongest pooled control in each. S vs K sawtooth −0.727% [−1.398,0.364], p95 ratio 1.010. Double burst −0.136% [−0.625,0.686], ratio 0.989. No 10% gain, neither interval excludes zero. M was the fixed oracle on 31/32, P on one. Since no purchase occurred, these held-out results assess refusal and overhead only. Seed resampling has limited resolution with four seeds. Fresh independent schedules and addresses, same investigator and shared input generation. 93840 mode-rounds across all stages including exploratory repeats, 1447649280 checked outputs, no mismatches. Peak 19800 KiB. Corrected the archive verifier's header offset without changing measurements. Next isolate layout construction and unique block coverage.

## 112-S — Revisit distance, inverse lifetime and coverage

[Protocol](../../research/drem-plus/112/protocol.md), [pilot](../../research/drem-plus/112/pilot/report.md), [final](../../research/drem-plus/112/final/report.md), [verification](../../research/drem-plus/112/README.md). Verified 111 first. Freeze a7fb749. Same M520, GCC 16.2.1 C++17 -O3, single thread, 1 GiB AS and 60 s per fixture. Eight pilot and sixteen final fixtures. Four traces per trial with two mapping generations, exact independent Python answers and tag simulation. Cold plus 101 paired shuffled rounds. All 34272 mode-rounds passed 748683264 word comparisons, including repeated data. Maximum RSS 19172 KiB. Both deliberate stale-state tests detected the fault.

**Order.** Every matched pair preserved logical request multisets, exact adjacent matches and coverage. Across four final stride traces, V32 fills rose 640 to 2560 with longer revisits, while V1024 stayed at 640. For alternating banks these counts were 896 to 3584 and 896 unchanged. At 128 slots stride increased to 1408 while banks reached 3584. Slot conflicts matter. This is synthetic direct mapping, not a measurement of CPU hardware misses.

**Lifetime.** Reusing the inverse halved map builds from four to two. At full capacity this saved 38.30–39.77% of median paired construction time across final fixtures and 3.59% [2.94,4.01] and 3.71% [2.87,4.22] of paired whole time by family. The pilot never showed a qualifying block victory against conventional controls, so no model was trained.

**Estimation.** Final mean absolute error in aggregate distinct blocks was 9 for sampled coverage, 72.5 for run extrapolation adjusted by the known visit count and 2076 for raw run extrapolation. Coverage required a full scan. Its median fixture probe time was 41418.5 ns against 22319 ns for the adjacency probe. Identical coverage with different miss counts refutes its sufficiency as a prediction of bounded residency.

**Decision.** V1024 vs logical per-key M on stride −29.071% [−29.932,−28.408], p95 ratio 1.316. Alternating banks −26.728% [−30.956,−24.492], ratio 1.276. Both speed and tail gates failed. Intervals are paired and resampled by seed then round on summed order pairs with 2000 replicates. Only four seeds per final family. The logical controls avoid the inverse entirely. Test whether its representation or materialization of whole blocks explains the remaining gap before investing in prediction.

## 113-S — Translation and lane occupancy

[Protocol](../../research/drem-plus/113/protocol.md), [pilot](../../research/drem-plus/113/pilot/report.md), [final](../../research/drem-plus/113/final/report.md), [replay and limits](../../research/drem-plus/113/README.md). Verified both 112 archives before coding. Freeze 56a88a9. GCC 16.2.1 -O3 C++17 on i5 M520. Two pilot seeds and four fresh final seeds per family. Matched four conditions crossing one or sixteen requested lanes and 64 or 32 occupied slots for 64 logical blocks. Four mixer traces per trial with two map generations. One cold and 101 shuffled paired rounds. No candidate cleared the pilot gate. No selector training.

**Translation alone is insufficient.** Logical eager blocks L lost against the strongest matched conventional control in every final fixture. Pooled per-key M led both families. On rotating visits L took 1223094 ns vs 950967 ns, paired gain −28.480% [−29.984,−27.467], p95 ratio 1.267. Mirrored visits 1175779 ns vs 939984 ns, −24.303% [−25.374,−23.386], p95 ratio 1.241. Both speed and tail gates failed. Family statistics sum the four conditions by seed and round before comparison. Paired 2000-replicate bootstrap over seeds and rounds, conditional on control. No generalization beyond these synthetic families.

**Filling.** At one lane R evaluated one sixteenth as many mixer values as L. Across final seeds and families the median fixture savings were 23.38% at 64 slots and 33.33% at 32 occupied slots. At sixteen lanes counts were identical, yet R saved 7.59% and 10.45% by those same summaries. Equal operation counts leave implementation effects open. R used 4480 auxiliary bytes vs Q's 8192 for 1024 slots each. R had the lowest marginal median in five final fixtures but no positive paired lower bound against the strongest control. No claim of superior performance.

**Representations.** With conflicts matched, arithmetic translation H saved 2.97–3.94% over L across the four condition medians. Versioned stored V lost 8.52–11.34% vs H. Version reuse V vs rebuilding B saved 7.16–7.93%. The unrestricted shuffle Y changed grouping itself. At sixteen lanes its 119888–123920 evaluations compared with 4096–7488 for L. Interpreting the entire Y penalty as address translation would be erroneous.

The first analysis invocation stopped on an obsolete import. Corrected before analysis, raw trials unchanged. All 57120 mode-rounds matched 467927040 expected words, including repeated observations. No counter mismatch. Peak RSS 23076 KiB. Negative tests detected stale masks and stale inverses. Next isolate how equal-work paths schedule stores and arithmetic before attributing the difference to any specific hardware mechanism.

## 114-S — Equal arithmetic and generated execution

[Protocol](../../research/drem-plus/114/protocol.md), [pilot](../../research/drem-plus/114/pilot/report.md), [final](../../research/drem-plus/114/final/report.md), [compiler and run details](../../research/drem-plus/114/README.md). Verified both 113 stages from be78a72. Freeze 2a54b76. Intel M520, GCC 16.2.1 -O3, two observation builds interleaved in one randomized driver. Four traces per fixture, independent Python integer reference, complete checkpoint verification. Matched ascending and permuted lane orders, spacing one or eight requests. E,V,R,W and Q matched mixer counts exactly on each fixture.

**Replication depends on build.** Demand R vs eager E on affine and alternate families saved 5.384% [4.328,6.058] and 2.271% [1.043,3.086] in total time at default optimization. With tree vectorization disabled, R lost 10.380% [8.935,11.597] and 9.676% [8.736,10.701]. Disabling it reduced E observation time 25.445% and 23.223%, while R observation changes were within 1% with intervals spanning zero. The supplementary [unchanged 113 source replay](../../research/drem-plus/114/historical/summary.json) shrank the R advantage from 7.08–12.51% to 0.05–1.06% on four exposed pilot streams. That experiment changes the entire translation unit and is excluded from the gate.

**Implementation evidence.** GCC vectorized the eager sixteen-lane fill into packed operations, expanding the constant multiplication into shifts and additions/subtractions. Scalar code used imul. The mask added 2.13–2.25% to default eager total time. R saved 1.71% and 6.22% vs W, which forced an extra memory read on misses. These interventions also affect register allocation and layout. Whole-process [perf measurements](../../research/drem-plus/114/diagnostic/report.md) on one pilot stream gave median 82.72 million cycles for default E vs 78.87 million for scalar E across three runs each. No isolation of stalls, store forwarding, cache level or single cause. No general claim against SIMD.

**Integrated failure.** Default R lost to scalar direct P on both final families, paired gains −13.077% [−13.814,−12.070] and −3.459% [−4.392,−2.340]. Respective p95 ratios 1.145 and 1.034. No training. Four independent seeds per family, paired bootstrap over seeds and rounds. 65280 primary mode-rounds including cold and 534773760 checked words, zero mismatches, peak 16856 KiB. Additional perf and historical runs excluded. UBSan and deliberately corrupted inputs tested. The result identifies a build interaction. A narrower intervention on constant multiplication is needed to test the proposed explanation.
