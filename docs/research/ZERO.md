# DRE-ZERO: Minimum Necessary Computation
This proposal originated on `research/dre-zero`. Genesis validation is recorded in the [reference-machine report](results/GENESIS-M520.md). The compound optimization stacks remain unvalidated.

## Research questions
Can shared relevance, dependency and representation structures eliminate more CPU work than isolated optimizations, at equivalent correctness and bounded visual error? Can the management cost remain below savings on older x86-64 CPUs with 4 GB RAM?

## Ten independently switchable capabilities
R01 adaptive/event-driven simulation; R02 hierarchical conservative visibility; R03 offline world compilation; R04 differential invalidation; R05 hybrid geometry; R06 perceptual sampling; R07 temporal reprojection; R08 spatial partitioning; R09 cache-oriented layouts; R10 SIMD with scalar fallback.

## Compound stacks
A spatial: R03,R08,R02,R05. B temporal: R01,R04,R07,R06. C representation: R05,R03,R09,R10,R08,R04. D relevance: R01,R02,R04,R08,R09,R03. E residual acceleration: R09,R10,R05,R06,R03,R08.
All stacks share data, not necessarily policy. Rendering visibility must never suppress causally relevant simulation.

## Proposed shared structures
- Stable entity and region IDs with generation counters; compact hot/cold arrays; bounded arenas.
- Region hierarchy: conservative bounds, occupancy, child ranges, activity and event deadlines. Separate static and dynamic structures where profitable.
- Dependency graph: versioned geometry, transforms, lights, materials and camera; conservative dirty propagation; epoch wrap/reset policy. Track old and new bounds and shadow/reflection dependencies.
- Canonical expression DAG: immutable typed nodes, exact structural equality after hash match, explicit transform references; no approximate deduplication without error bounds. Limit graph depth and cache size. Compare flattened evaluation against indirection.
- Tile state: depth, validity, dependency versions and history age; reject disocclusions and invalid samples; bounded history and full-render fallback.
- Scheduler: deterministic event ordering, analytic evolution only between valid events, collision/interaction deadlines and subsystem-specific relevance.
- Kernel dispatcher: representation-specific batches, scalar reference, detected SSE2 or newer paths, no global AVX requirement.

## Cost model
For sequential conditional reductions r_i, remaining work W = W0 * product(1-r_i). This is not whole-frame speedup. Measure T = fixed + surviving work + traversal + invalidation + cache management + reconstruction + scheduling. Enable a technique only when estimated saved cost exceeds its overhead plus a hysteresis margin. Use periodic probes to prevent stale estimates; correctness never depends on the predictor.
Pair interaction I(A,B) = T(A)+T(B)-T(0)-T(A+B), with positive values indicating extra absolute savings beyond additive expectation. Also report multiplicative reference T(A)*T(B)/T(0), with fixed overhead caveats. Report quality and memory alongside timings.

## Experimental protocol
Use the Genesis validation gates and benchmark harness. Compare baseline, ten singles, 45 pairs, five stacks, all-enabled and leave-one-out variants. Use deterministic seeds and camera paths, randomized configuration order, warmup, repeated trials, median/p95/p99, checksums, error bounds, peak memory, allocations, and instructions and cache misses when available. Separate setup and runtime and include bookkeeping. Report negative results and hardware/compiler flags. Draw full-engine conclusions from end-to-end measurements.
Scenes: static throne room/spinning cube, moving corridors, dense city, wilderness, 100k entities, geometry gallery, dynamic lighting, million primitives. Include adversarial all-dirty, all-visible, random motion, low-reuse and tiny scenes. No claimed savings until measured.

## Milestones
Z00 design and prior-art inventory (this document).
Z01 Genesis validation and benchmark harness.
Z02 shared compact data and scalar controls.
Z03 spatial stack and conservative visibility.
Z04 temporal stack and event correctness.
Z05 canonical mathematical DAG and offline compiler.
Z06 relevance hierarchy and adaptive bypass.
Z07 residual SIMD/cache/perceptual kernels.
Z08 factorial interaction benchmarks and error analysis.
Z09 lab integration with independent toggles and telemetry.
Z10 regression, memory budgets and minimal runtime.
Use the acceptance criteria below before integrating stack implementations into the engine.

## Prior-art starting points (bibliography, not novelty claims)
- Teller and Sequin, Visibility Preprocessing for Interactive Walkthroughs (1991).
- Nehab et al., Accelerating Real-Time Shading with Reverse Reprojection Caching (2007).
- Ragan-Kelley et al., Decoupled Sampling for Graphics Pipelines (2011).
- Kämpe et al., High Resolution Sparse Voxel DAGs (2013).
- Wald et al., Embree: A Kernel Framework for Efficient CPU Ray Tracing (2014).
- Hasselgren et al., Masked Software Occlusion Culling (2016).
- Perceptual Model for Adaptive Local Shading and Refresh Rate (2021).
Detailed source verification and literature review remain pending.

## Acceptance
Equivalent exact state for exact methods; explicit bounded errors for approximations; no missed causal events or false occlusion; measured end-to-end net savings; bounded memory; headless Release/Debug and CTest, sanitizers where available. Keep conventional controls. No mandatory new dependencies.
