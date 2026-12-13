# DRE-Math+ closed experimental program

Status: proposed, not executed. Philosophy is inspiration, not evidence of fundamental physics. Each numbered iteration is independently runnable with frozen fixtures, seeds 0–9, disjoint tuning/test seeds, explicit precision, resource limits (4 GiB machine, 1 GiB process, 60 s per fixture), and a machine-readable report. Record total encoded bytes including decoder-specific tables, seeds, residuals and metadata; compare equal fidelity against raw, zstd, procedural, sparse Fourier or graph baselines as appropriate. Shared general-purpose decoder code is reported separately. Measure encode/decode/query time, peak RAM and errors; no hidden access to source at decode. Pass thresholds below are proposed, not results. Keep negative results. Random controls must not be claimed compressible universally.

## Candidate algebra
Element E=(amplitude, frequency vector, phase); evaluation F(q)=sum A cos(k dot q+phase). Define merge as addition of fields, bind as multiplication (sum/difference frequency expansion), shift as phase translation, observe as a specified projection, residual as explicit correction. Relational graph variant uses weighted edges and graph Laplacian modes. Prime basis uses log(p), with integer exponent vectors for exact multiplicative identity; floating phase is approximate. These are candidate combinations of known mathematics, not claimed novel theorems. Use finite domains and explicit quantization.

## Iterations
- DREM+001 Resonance alphabet: reconstruct 4096 samples of eight-mode signals; compare FFT and raw; pass normalized RMSE <=1e-6 and smaller than raw. Include noise control.
- DREM+002 Harmonic binding: encode products of two eight-mode fields using sum/difference modes; compare direct evaluation; pass max absolute error <=1e-6 on 4096 points, report mode explosion.
- DREM+003 Prime-log arithmetic: encode integers 1..65536 as prime exponent vectors and phase signatures; compare binary integers and factor lists; exact roundtrip for all, test phase collisions and finite precision; compression hypothesis passes only if total bytes beat binary.
- DREM+004 Emergent shape: reconstruct sphere, torus and irregular voxel object on 64^3 grid from thresholded fields; compare SDF, mesh/voxel and sparse Fourier; pass IoU >=0.99 and smaller than best equal-fidelity baseline.
- DREM+005 Relational space: reconstruct pairwise distances of a 256-node synthetic geometric graph from graph modes; compare coordinate and graph encodings; pass normalized distance RMSE <=0.01, report ambiguities up to isometry and disconnected cases.
- DREM+006 Phase evolution: encode 1024 frames of coupled oscillators from initial state and rules; compare delta/zstd and conventional simulator; pass trajectory normalized RMSE <=0.01 and smaller than frame baseline; compare against simulator separately.
- DREM+007 Hierarchical resonance: encode repeated but locally varied 128^3 voxel world using reusable modes, transforms and residuals; compare octree, procedural and zstd; exact occupancy, smaller than best baseline.
- DREM+008 Observer projection: query slices, rays and local neighborhoods directly from encoded world without full reconstruction; compare indexed voxel/SDF controls; exact occupancy and first-hit voxel, median query time <= baseline, lower peak memory.
- DREM+009 Coupled systems: encode 4096-node oscillator network with sparse interactions and 256 steps; compare sparse graph simulator and snapshots; normalized trajectory RMSE <=0.01 and lower storage than best equal-fidelity baseline; report stability.
- DREM+010 Spectral grammar: infer reusable field rules from training worlds, encode held-out worlds with explicit residuals; compare dictionary, procedural and compression controls; exact occupancy and >=10% fewer bytes than best baseline.
- DREM+011 Adversarial boundary: repeat tests on noise, discontinuities, unique structures and chaotic trajectories; pass exact or declared error contract and detect cases where fallback is cheaper; no universal compression claim.
- DREM+012 Closed world: combine static 128^3 terrain, 4096 entities, 256 ticks, relations and local queries; compare conventional procedural + sparse state + zstd baseline; exact discrete state, continuous normalized RMSE <=0.01, >=10% smaller total bytes, query median no slower than baseline. Freeze decoder and test on unseen seeds.
- DREM+013 Scale and navigation: scale closed world to 256^3 and 16384 entities, 256 ticks; 1000 deterministic path/local queries; exact discrete query answers, <=1% continuous error, peak RAM <=1 GiB, report latency and storage scaling versus conventional controls.
- DREM+014 Ablation and synthesis: remove each candidate operator/basis in turn on frozen DREM+012/013 tests; retain only measurable improvements; publish Pareto frontier and negative results. Pass reproducibility if independent reruns match hashes for discrete outputs and declared tolerances for continuous outputs.

Each iteration gets its own directory, fixture generator, reference implementation, candidate implementation, test runner and result JSON. No iteration requires success of earlier iterations; freeze a reference implementation of any dependency. Integrate into DRE World Lab only after standalone validation. No claim that this proves the Riemann Hypothesis or a frequency-based ontology.


## Research constitution
Encode relationships before objects; compute necessary observations before full reconstruction; invent alternatives when existing methods obstruct progress, but verify them against independent controls. No assumption of universal compression or new physical laws.

## Generation II — geometry
Each line specifies fixture; control; acceptance gate. Apply the common resource, seed, reporting and accounting rules above. Unless specified, numerical errors are normalized RMSE <= 1% and discrete answers must match exactly. Performance hypotheses require improvement over the strongest equal-fidelity control, not merely raw storage.
- DREM+015 Coordinate Independence: 256-point clouds under 100 rigid transforms; distance-matrix and coordinate controls; invariant encoding or equivalent decoded distances, smaller than best control.
- DREM+016 Emergent Dimensionality: 128-point samples of 1–6 dimensional manifolds plus noisy variants; PCA and intrinsic-dimension estimators; recover clean dimensions on every seed, report noise failure threshold.
- DREM+017 Dimensional Folding: 4D and 5D hypercube grids with 4096 samples; tensor and coordinate controls; exact adjacency and <=1% distance error, report storage.
- DREM+018 Relational Distance: weighted 256-node graphs with known shortest paths; Dijkstra and landmark embedding; exact discrete path lengths or <=1% declared approximation, faster median queries.
- DREM+019 Spectral Topology: 64^3 voxel spheres, tori and disconnected objects; cubical homology control; exact Betti numbers, include isospectral counterexamples and report ambiguity.
- DREM+020 Emergent Curvature: sampled plane, sphere and saddle; mesh curvature control; correct curvature sign away from singularities and <=5% magnitude error.
- DREM+021 Geometric Equivalence: 100 pairs of transformed and distinct fields; canonical mesh/field comparison; zero false equivalences on frozen fixtures.
- DREM+022 Infinite Extension: periodic and aperiodic rule-generated tiles; procedural generator control; exact 1000 queries at coordinates up to 10^9 with bounded memory; no claim of verifying infinity by sampling.

## Generation III — mathematical invention
- DREM+023 Resonance Calculus: differentiate/integrate 100 finite trigonometric sums; analytic and automatic differentiation controls; max error <=1e-6, report cost.
- DREM+024 Relational Arithmetic: 10000 bounded integer operations; native integer and symbolic controls; exact results including overflow contract, report cost.
- DREM+025 Phase Logic: all truth tables up to three inputs and 100 random circuits; Boolean evaluator; exact truth tables, report noise margins and operation count.
- DREM+026 Interference Algebra: 100 bounded linear transforms encoded as wave combinations; matrix multiplication control; max error <=1e-6, compare arithmetic count.
- DREM+027 Spectral Factorization: 64 synthetic mixed signals plus noise; FFT, sparse pursuit and dictionary controls; <=1% reconstruction error and smaller equal-fidelity encoding.
- DREM+028 Mathematical Mutation: enumerate bounded expression rewrites on 100 training expressions; standard simplifier; prove identities symbolically or exhaust finite domains, test held-out expressions, reject unverified rewrites.
- DREM+029 Recursive Mathematics: recursive trees to depth 16; DAG and grammar controls; exact subtree queries, smaller encoding or faster queries.
- DREM+030 Mathematical Evolution: fixed search budget on mixed field workloads; random search and conventional autotuner; >=10% held-out improvement in chosen cost with unchanged error contract.

## Generation IV — emergent systems
- DREM+031 Emergent Matter: coupled lattice fields on 64^2 grid for 512 ticks; standard reaction-diffusion simulator; predefine persistence as connected pattern surviving 128 ticks, compare stability and cost.
- DREM+032 Emergent Motion: translated localized wave packets over 256 ticks; explicit advection control; centroid trajectory <=1% error and bounded shape drift.
- DREM+033 Emergent Attraction: two localized patterns with specified coupling, 100 initial separations; conventional pair-force control; reproducible decreasing separation in predefined attractive regime, report energy and exceptions.
- DREM+034 Emergent Repulsion: colliding localized patterns across 100 initial conditions; collision solver; predefined exclusion threshold respected, report overlap and conservation error.
- DREM+035 Spectral Conservation: closed Hamiltonian oscillator network, 1024 ticks; symplectic integrator; relative invariant drift <=1e-4, distinguish exact identities from numerical observations.
- DREM+036 Emergent Causality: 1024-event dependency DAG; topological sort; exact reachability and no ordering violations, report cycles separately.
- DREM+037 Self-Organization: 64^2 local-rule lattice, 512 ticks; cellular automaton control; predefined cluster/order metrics exceed shuffled null on held-out seeds, compare cost.
- DREM+038 Mathematical Ecosystem: 4096 interacting agents, 256 ticks; agent simulator; exact discrete event accounting, continuous error <=1%, report persistence and resource balance; no claim of biological life.

## Generation V — observation and computation
- DREM+039 Observer-Dependent Resolution: 1000 camera queries in closed world; octree/LOD control; image error <=1% and lower peak memory or latency.
- DREM+040 Multiple Observers: eight concurrent views over 256 ticks; shared-state renderer; exact shared discrete state and consistent timestamps, report throughput.
- DREM+041 Nonlocal Queries: 1000 random distant point and region queries; indexed sparse storage; exact answers, lower median latency or storage; no physical nonlocality claim.
- DREM+042 Predictive Resonance: periodic and chaotic trajectories, horizons 1–256; direct stepping and fast exponentiation; <=1% error on declared supported class, report failure horizon and fallback.
- DREM+043 Computational Interference: 100 expression DAGs with redundant terms; common-subexpression elimination and compiler optimization; exact integer or <=1e-6 floating output, fewer operations and measured speed.
- DREM+044 Spectral Memory: 10000 key/value records with structured and random payloads; hash map and zstd; exact retrieval, lower bytes at comparable latency on structured class, report random limits.
- DREM+045 Self-Optimizing Mathematics: mixed query trace with changing workload; static and adaptive conventional controls; >=10% total runtime improvement including rewrite cost, no correctness regression.

## Generation VI — mathematical universe
- DREM+046 Universal Encoding: typed geometry, graph, logic and dynamic state fixtures; separate best conventional codecs; exact discrete roundtrip and <=1% continuous error, report aggregate size and query cost; universal means common interface, not universal compression.
- DREM+047 Billion-Element World: implicit 1000^3 logical cells, structured and irregular patches; procedural sparse world control; 1000 exact point/region queries, <=1 GiB peak process memory, report logical versus materialized size and latency.
- DREM+048 Inverse Reality: infer rules from 100 synthetic systems with hidden parameters; system identification and symbolic regression; held-out trajectory <=1% error on identifiable cases, report non-identifiability.
- DREM+049 Mathematical Discovery: bounded candidate identity search with known and withheld examples; symbolic simplifier and enumerator; independently prove each accepted identity or exhaust its finite domain; do not claim novelty without literature review.
- DREM+050 Genesis: frozen decoder combining validated operators on unseen structured worlds with geometry, entities and 256 ticks; best composite conventional control; exact discrete state, <=1% continuous error, >=10% lower total encoded bytes, no slower median query, <=1 GiB RAM. Report failed gates and ablations.

## Execution and continuation
Each iteration is closed independently; failed dependencies use frozen reference controls. Freeze fixture definitions and thresholds before implementation. Use explicit wall-clock limits; timeout is a recorded result, not a pass. Report p50/p95/p99, bytes, RAM, precision, hardware, compiler, seeds, hashes and negative results. DREM+050 is an epoch boundary, not a project endpoint. No experiments 015–050 have been implemented or run.
