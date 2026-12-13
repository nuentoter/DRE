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
