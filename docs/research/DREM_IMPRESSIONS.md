# DRE-Math+ — Discovery impressions

Append an entry after every experiment, including failures. Separate measured observations, interpretations, established mathematics, and genuinely unverified novelty. Explain what surprised us, what changed our thinking, and what to try next. Never describe a proposed result as measured.

## Entry 000 — Before experiments
Our working idea is to encode relationships rather than enumerate objects. Frequency representations are established mathematics; the interesting question is whether a combination of spectral, relational and recursive representations can outperform strong conventional encodings on complex systems. No experimental evidence yet.

## Entry 001 — Resonance Alphabet pilot
Executed 30 fixtures (10 seeds each) on AMD EPYC 9V74 x86-64, Python/NumPy/SciPy, one BLAS thread. Eight continuous-frequency modes fitted from samples, without access to source parameters. Median relative L2 errors (FFT / fit): aligned 1.75e-14 / 1.52e-14; off-grid 0.3475 / 2.43e-14; noise 0.9874 / 0.9863. All 20 structured fixtures met 1e-6; no noise fixtures did. Estimated payload 200 bytes versus 32768 raw and 168 for eight FFT bins. Median off-grid encoding 279 ms versus 0.205 ms FFT. These are modeled payload sizes, not serialized file sizes.

Impression: the choice of mathematical vocabulary matters enormously. A signal that appears complicated in a fixed frequency grid may be simple in a freely positioned basis. The encoder pays to discover that basis. This is known nonlinear sinusoidal fitting, not a novel mathematical discovery. Noise demonstrates the limit. Next investigate binding and whether discovery cost can be amortized. Pilot only: no enforced memory/time budget, independent held-out validation, actual serialization, equal-error full FFT baseline, or target laptop measurements yet. Do not mark formal iteration complete.

## Entry 002 — Harmonic Binding pilot
30 fixtures, 4096 samples, 10 seeds per class, eight modes per operand, NumPy with one OpenBLAS thread in cloud container. Maximum absolute errors grid/offgrid/shared: 2.57e-13 / 2.30e-13 / 2.94e-13. Median resulting mode counts 77 / 128 / 52.5. Median direct evaluation ms 1.058 / 1.042 / 1.019; binding alone 0.261 / 0.253 / 0.233; binding plus expanded evaluation 11.620 / 20.155 / 7.083. All accuracy gates passed, expanded evaluation lost on speed. Pilot only, not full resource or independent validation.

Impression: interacting simple patterns can produce a large expanded expression. Shared frequencies reduce the explosion. Preserve the interaction itself as a factorized expression DAG and expand selectively only when beneficial. This is analogous to established symbolic factorization and lazy evaluation, not a new theorem. The candidate DRE-Math+ contribution would be an adaptive representation policy across spectral and factorized forms. Test that policy later rather than assuming it wins.

## Entry 003 — Prime Resonance Arithmetic pilot
Executed all integers 1..65536 in Python. Exact factor-vector roundtrip 65536/65536; log/exp maximum absolute error 1.1641532182693481e-10; rounded reconstruction 65536/65536. Serialized factor records (one count byte plus three bytes per prime/exponent) total 581635 bytes vs 131072 bytes for uint16 offset n-1, ratio 4.4375. Phase log(n) modulo 2pi quantized to 8/16/24/32 bits gave 256/29487/65535/65536 distinct signatures respectively. Runtime 0.395 s excluding sieve construction. No enforced resource budget or independent validation; no arithmetic speed comparison. Compression gate failed for this codec.

Impression: a frequency can preserve multiplicative structure while obscuring identity when wrapped into a phase. A richer mathematical description is not automatically a smaller one. Consider a dual representation: exact integer or exponent vector for identity, phase for approximate relational queries. Keep exponent form only when repeated multiplicative operations justify conversion and storage. This is established prime factorization and logarithmic arithmetic, not a new theorem or evidence for the Riemann hypothesis. Next: emergent geometry.

## Entries 004–013 — Batch pilots
Executed in Python/NumPy/SciPy cloud container, single OpenBLAS thread. These are partial pilots, not formal validation.
- 004: 64^3 sphere/torus/irregular occupancy FFT truncation. IoU at 8192 coefficients .998426/.997463/.988182; estimated 163840 bytes versus packed zlib 766/788/1952 bytes. Spectral storage loses; sharp boundaries favor other representations.
- 005: ten weighted 256-node geometric graphs, three nontrivial Laplacian eigenvectors, fitted global scale. Distance relative L2 errors .245–.572. Fails 1% gate; scale fitting uses reference distances, so not a standalone decoder. Relationships alone need appropriate inverse methods.
- 006: ten 32-oscillator linear systems, 1024 ticks. Analytic eigenmode solution vs velocity Verlet relative L2 error <=9.40e-5; rule payload 8704 bytes vs 262144 raw history, zlib ~251 KiB (251000 bytes). Both conventional simulator and spectral solution share rule payload. Time-indexed evaluation is promising for linear systems.
- 007: ten 128^3 repeated-tile worlds, exact reconstruction from eight packed tiles and IDs, 4608 bytes vs zlib 169562–176910 bytes. Conventional dictionary/procedural control can match; no novel advantage established. No local variation in this pilot.
- 008: 100000 point queries, exact, dense 1.49 ms vs tile 2.76 ms; representation arrays 2097152 vs 33280 bytes. Not peak RAM; no rays/slices. Trade memory for query arithmetic.
- 009: periodic 4096-node linear oscillator ring, 256 ticks, FFT diagonalization vs Verlet error .000114725, rule payload 65544 vs 8388608 snapshot bytes; spectral 106.16 ms vs stepping 30.71 ms. Full history slower; investigate isolated time queries.
- 010: learned eight binary templates from clean training tiles, held-out noisy tiles seeds 10–19. Exact residual reconstruction; payload 2335–2373 bytes vs zlib 3191–3267; identical to conventional dictionary baseline, so 10% advantage fails. Template sharing plus residual is useful but established.
- 011: ten random 32768-byte payloads, zlib 32784 bytes, tagged raw fallback 32769, exact. Only noise tested; adaptive refusal to compress matters.
- 012: 128^3 repeated-tile terrain, 4096 entities with constant integer velocities, 256 ticks; exact positions vs stepping. 53760 bytes candidate and conventional procedural baseline, compressed position history 3384350 bytes (terrain excluded from history). No advantage over matched procedural control. No interactions or continuous state tested.
- 013: 256^3 logical cells, 16384 entities, 1000 time-indexed position queries exact vs stepping; vectorized batch 0.1124 ms, representation arrays 430080 bytes. No pathfinding, terrain queries or measured peak RAM yet.
Plain-language synthesis: the same world can have multiple useful descriptions. Frequencies are good for smooth periodic behavior; dictionaries for repeated structures; rules for predictable motion; raw data for noise. The promising direction is an adaptive typed expression system that chooses representation based on measured cost and query needs. None of these pilots demonstrates new mathematics or physical ontology. All timings are cloud-only, payload accounting incomplete, and formal gates remain open.

## Entry 014 — Synthesis impression (not executed ablation)
Candidate Adaptive Relational Mathematics (ARM): choose among spectral, relational, recursive and explicit representations by measured query cost, fidelity and storage. Seven candidate principles: adaptive representation, deferred emergence, resolution-dependent distinguishability, temporal addressability, archetypal encoding, selective materialization, mathematical refusal. The earlier pilots suggest representation choice matters more than frequency alone. Formal ablation remains pending.

## Geometry pilots 015–022
Executed six partial tests in Python/NumPy/SciPy, single BLAS thread. 015: ten 256-point clouds, rigid transforms preserve pairwise distances to max absolute 2.665e-15; no compression comparison. 016: SVD recovers all 60 clean linear subspace dimensions 1–6; nonlinear/noisy cases pending. 017: ten 4096-sample 5D integer coordinate sets, base-four packing exact; adjacency and storage comparison pending. 018: 16-landmark lower-bound graph distance estimates on ten connected 256-node graphs, relative L2 error 17.41–23.28%, fails 1% gate. Initial disconnected fixture exposed invalid infinity subtraction; revised fixture adds chain edges. 019 not run. 020: finite differences at origin recover Gaussian curvature plane 0, saddle -4, sphere 1.005031 at h=.1 and 1.0000005 at h=.001; mesh control pending. 021 not run. 022: Thue–Morse parity rule matches independent binary-string reference for 1000 random indices below 1e9; periodic case and resource comparison pending. No formal gates closed.

Impressions: invariance can remove arbitrary viewpoint, but distance matrices can cost more than coordinates. Dimensionality and coordinate count are different; packing five coordinates into one integer does not erase information or create a lower-dimensional geometry. Landmark distances are useful bounds rather than reliable exact distances. Curvature can be inferred locally without a whole mesh in smooth analytic cases. A tiny rule can address a huge sequence without generating its prefix, but this is established mathematics and not a universal compression result. The promising new engineering question is whether a typed representation can carry explicit guarantees (exact identity, lower bounds, approximate observations) and select operators accordingly. No new theorem claimed.

## Generation III — pilots 023–029
Executed Python/NumPy runner in cloud container with one OpenBLAS thread. 023: 100 eight-mode fields, 4096 samples, analytical derivative versus centered finite difference h=1e-5, max discrepancy 5.139341396898089e-7; integration and timing pending. 024: 10000 exact prime exponent vector multiplications, all correct; addition and conversion cost pending. 025: phase sign multiplication XOR all four cases correct; other gates and circuits pending. 026: 100 16x16 matrix-vector products versus explicit linear superposition, max error 2.220446049250313e-15; not a wave implementation. 027: 64 aligned eight-mode signals, sparse FFT max relative error 2.1171393461739357e-14; noise and alternative baselines pending. 028: exhaustive bounded distributivity check on 4913 triples in [-8,8], all correct; arithmetic operations 3 to 2, known identity, no automated discovery yet. 029: analytic count for identical binary subtrees depth 16, 131071 expanded nodes versus 17 unique DAG nodes; no measured serialization or query benchmark. 030 not executed.

Impressions: operation-dependent mathematics may be more useful than a universal representation. A representation should carry derivative, bound, query and transformation capabilities. Rewriting an expression can reduce work without changing meaning; shared recursive subexpressions can reduce structural redundancy. Neither is new mathematics. Candidate next step: typed expression DAG with exact rewrite rules, explicit error contracts, and workload-dependent cost selection; compare against conventional compiler simplification and autotuning. No formal gates closed. Also record principles 8–10 from geometry: intrinsic dimensionality, partial mathematical certainty, mathematical addressability.

## Generation IV — executed pilots 031–038
Python/NumPy, cloud, one OpenBLAS thread. 031: 256-cell Gaussian diffusion 100 steps, mass error 3.552713678800501e-15, peak ratio .6665385137057677; persistent localization not achieved. 032: Fourier shift 37 cells, max error 3.3306690738754696e-16 vs roll. 033/034: two-body signed quadratic potential, velocity Verlet dt=.001 for 1000 steps, separation 2 -> 1.080604541613687 / 3.086161171697069; zero momentum. 035: maximum absolute energy drift 3.4527442194232094e-7 across those cases. 036: nearest-neighbor update, 257 cells, 40 steps, zero nonzero cells outside causal cone. 037: ten 128-oscillator identical-frequency Kuramoto systems, 500 steps dt=.02 coupling 2; mean initial order .08199618504237714, minimum final .999999978346312. 038: Lotka–Volterra RK4 10000 steps dt=.01, initial (2,1), min population .40637574112840347, max 1.999999944877686, invariant drift 8.817657715098903e-11. All are limited established-model pilots, no formal gates closed or performance advantage measured.

Impressions: conservation is not persistence; localization requires additional structure. Distinguish state encoding from behavioral encoding. Local dependency cones can restrict recomputation; synchronized groups may admit aggregate representations if residuals are bounded. Invariants can act as mathematical contracts. Ecosystem behavior can emerge from coupled rules, but a two-population model is not life. Candidate principles 15–18: behavioral encoding, invariant-preserving operators, causal locality, adaptive collective representation. Also explicitly record Generation III principles 11–14: operation-dependent mathematics, mathematical mutability, structural singularity, invariant identity; mathematical polymorphism is a candidate engineering framework, not a theorem.

## Generation V — executed pilots 039–045
Python/NumPy single BLAS thread, seed 39. 039: relative L2 errors at Fourier cutoff 1/7/100 = .28749429145/.00957782351/6.085e-16. 040: eight observers, 16000 requests, 8306 unique, 7694 redundant, exact answers. 041: prefix sums, 1000/1000 exact interval queries, 800008-byte index. 042: known-frequency least squares trained on first 1024 samples, next 1024 RMSE 1.983e-16 clean, .09803475 with independent noise. 043: integer cancellation v+w-v=w, 100000 elements exact, theoretical 200000 arithmetic operations eliminated, no timing or automatic rewrite. 044: known-frequency least squares denoising, raw RMSE .10197438, fitted .00510434, 32 coefficient bytes versus 16384 raw bytes, basis metadata excluded. 045: actual tagged serialization of 90 blocks of 4096 bytes; 30 constant, 30 zlib, 30 raw selected; all exact; 124380 bytes vs tagged zlib 125515 (0.904% savings). No timing or held-out workload; conventional adaptive codec baseline not beaten.

Impressions: observation is a workload, not a physical ontology. Candidate principles 19–23: progressive observation, shared evaluation, query-specific indexing, predictability-aware scheduling, cost-aware representation selection. Cancellation and denoising must respect exact versus approximate contracts. The adaptive codec shows a modest real byte advantage over a single codec, not novelty. Next generation should combine these with causal locality and measure total costs, including indexes, metadata, conversion, cache invalidation and selection. No formal gates closed.

## Generation VI — executed pilots 046–050
046: 60 mixed 4096-byte blocks, all exact, adaptive framed bytes 83743 vs tagged framed zlib 84491. 047: periodic 1024^3 logical voxel domain, 16^3 binary tile, estimated packed payload 520 bytes, 100000 queries all match scalar periodic reference, batch 7.940267 ms; no unique billion-cell world or measured peak memory. 048: affine least squares on 32 observations, 1968 held-out maximum error 1.7763568394002505e-15; model family supplied, nonuniqueness remains. 049: polynomial degrees 0–6 fitted on 100 samples, selected degree 2 using 100 validation samples, error 1.3322676295501878e-15; no independent final test or unrestricted discovery. 050: periodic terrain and 16384 ballistic entities, 100000 queries (deliberately duplicated half), 49680 unique, exact agreement with vectorized direct baseline, representation arrays 397312 bytes, single timing direct 21.055578 ms vs deduplicated 15.921035 ms. No interactions, peak memory, repeated timing, matched caching baseline or target laptop measurements. All partial pilots; formal validation 0/50, 46 investigated, 014/019/021/030 outstanding.

Impressions: logical extent differs from information content; inverse observations do not establish unique ontology; prefer simplest adequate model; shared evaluation can pay off but must include dedup overhead. Genesis is a preliminary integration, not a novel mathematical system or proof of superiority. Next close skipped pilots, archive runners and results, freeze held-out workloads and compare against conventional adaptive/cached procedural baselines with resource enforcement. Candidate principles 24–27: extensible representation, logical extent independence, observational nonuniqueness, minimal adequate explanation.

## Epoch I closure — 014, 019, 021, 030
Executed closure.py in cloud container, NumPy/SciPy/NetworkX, seed 14019, one OpenBLAS thread. 014: 16384 entities, 100000 requests (half duplicated), 15 repeats, exact answers; median/p95 ms direct 8.851/22.779, dynamic dedup 13.526/19.296, preindexed 5.146/6.562; index 1197600 bytes, construction excluded from preindexed timing. Not full integrated ablation. 019: star K1,4 vs C4 plus isolated vertex, adjacency spectra equal to 3.84e-17, components 1/2, cycle ranks 0/1, Laplacian zero multiplicities 1/2. Established cospectral counterexample, not general topology recovery. 021: 100 labeled 64-point rigid transformations (including reflections), maximum pairwise distance discrepancy 3.55e-15; 100 perturbed negatives minimum maximum discrepancy .0109314; unlabeled matching and chirality not tested. 030: 100 sparse integer polynomials, select dense/Horner/sparse by explicit modeled operation count, 10000 exact held-out evaluations, alternative selected 100/100, mean modeled reduction 65.8889%; no runtime claim, no autonomous invention or strong compiler baseline. All 50 iterations now have partial pilot coverage; formal validations 0/50.

Impressions and candidate principles 28–31: Transformation Economics (amortize conversion and indexing); Complementary Mathematical Signatures (one spectrum need not determine identity); Equivalence Contracts (state exactly which transformations preserve meaning); Verified Mathematical Selection (verify semantics before optimizing modeled cost). Epoch II should prioritize actual serialized representations, repeated end-to-end timings, independent fixtures and matched conventional baselines. No new theorem established.

## Entry 051-P — Closing Epoch I: Mathematical Genesis
Retrospective, 2026-12-12. From now on this is the philosophical journal; historical measurements remain intact. Scientific claims belong in DREM_SCIENTIFIC.md. I reviewed all 50 recorded pilot summaries, not every raw run; none is formally validated.

We began by asking whether numbers are shadows of shape and shape a manifestation of frequency. The more interesting question now is what remains unchanged when the mathematics expressing a thing changes. 019 shows adjacency cospectrality can conceal even connectivity; 003 shows phase can conceal integer identity. Frequency is a vocabulary, not demonstrated ontology. 015/021/028/030/032 suggest identity can survive changes of expression, but only relative to a declared equivalence contract. Reflections, labels, precision and history may matter. This resembles established abstraction and equivalence, not a new theorem.

Existence versus observation: 006/013/022/039/041/047/050 suggest a rule can answer questions without enumerating every state. A billion periodic cells are not a billion independent facts. Whether implicit definition constitutes existence is a philosophical question, not a physical inference. Behavior versus state: 031 conserved quantity while losing localization; 037 organized identical oscillators under prescribed coupling; 038 generated population cycles. Persistence may depend on organization, not just conserved substance. A forest might change between individual, collective and field descriptions, but reconstructing forgotten individuality is impossible without retained information or a declared approximation.

Failures reconsidered: 001 off-grid discovery was expensive, 002 expanded binding exploded, 009 full spectral history was slow; together with 023/029/030/042 they suggest retaining factorized generators and paying discovery cost only when future queries justify it. 004 sharp geometry lost to packed zlib, 005 and 018 relational distances failed accuracy, 019 spectrum failed uniqueness; 020/021/039 suggest complementary local geometry, exact identity and certified bounds rather than universal spectral reconstruction. 003 prime vectors inflated storage, yet 024 makes multiplication easy: operation-specific auxiliary forms, not replacement arithmetic. 007/010/012 matched conventional controls, 008 traded speed for memory, 045/046 yielded under 1% against weak codec controls: useful engineering is not novelty. 011 and 042 remind us to refuse invented structure in noise. 044 denoising is not exact memory. 050's single speedup was contradicted by 014 dynamic dedup; preindexing may help repeated workloads only after paying setup and memory costs. 017 packing does not reduce information; 016 clean linear dimensionality does not imply nonlinear recovery. 025 XOR is incomplete logic, 026 superposition does not erase work, 043 exact integer cancellation does not transfer blindly to floats. 033–035 prescribed forces and numerical conservation are not emergent physics. 036 local causality is promising only with explicit dependency guarantees. 048/049 infer within supplied model families, not unique reality or autonomous invention.

My strongest impression is that mathematics may be treated as a changing language of invariant relationships. The great computational possibility is not a universal equation but a system that can choose, verify and change its own descriptions. Its greatest danger is mistaking convenient approximation for identity. Mathematical refusal is essential: preserve raw facts when structure is absent or uncertain. No claim about the Riemann hypothesis, physical reality or novel mathematics follows from these pilots. Epoch II should try to disprove our architecture before celebrating it. The next prompt is DREM_EPOCH_II_PROMPT.md; the scientific journal will record evidence independently.

## 051-P — Repetition and identity
All eleven recovered programs ran again; ten archived outputs matched under a coarse timing-exclusion filter. Repetition is not independent confirmation. The distinction between an identity contract and a convenient comparison is already visible in our own audit: a broad filter can hide meaningful differences. Preserve provenance, narrow the comparison contract, and distinguish repeatability from truth. The absence of a separate 003 archive remains a gap. No new mathematical or physical conclusion follows.

## 052-P — Identity has a domain
A polynomial can retain exact identity across zero padding and evaluation forms; floating cancellation fails at large magnitude. Identity is not a universal license to rewrite: the domain and arithmetic semantics determine permissible transformations. Horner's established method is faster in this pilot, not evidence of a novel engine. Our language must make refusal explicit and distinguish finite tests from proofs.

## 065-P — The cost of changing language
Factorization and temporal addressing work when the workload matches the representation. A localized nonlinear wave persisted where diffusion failed, but this is a known soliton, not matter or a new physical law. Synchronization concealed individual deviations: collective similarity is not identity. Landmark bounds can be useful without being exact. Genesis II again showed that managing shared observations can cost more than answering them. The matched adaptive control defeated our policy's claim to advantage. The philosophical lesson is restraint: a change of language is useful only when it preserves the relevant facts and costs less than remaining in the old language. Epoch II screening supports a collection of established techniques, not a superior universal mathematics. Revisit the failed aggregate and dedup tests with residual contracts and reusable indexes, not weaker controls. No formal validation yet.

## 066-P — Individuality within collective expression
A shared waveform plus residuals retained individual deviations within .005 absolute error in synthetic data. This is not exact identity, nor evidence of superior compression: direct quantization may be smaller. The distinction between shared organization and individual variation is useful, but its computational value must be earned against a matched control.

## 067–069-P — Conditional collectivity
Residual quantization beat direct quantization on three structured fixtures but lost on high variation. Collectivity is conditional, not a universal identity. Workload size changed the preferred sine representation; measured selection matched four held-out request batches at the same sizes. Reusable equivalence indexes still lost to cheap direct lookup: knowing sameness can cost more than recomputing. Candidate principles 33 conditional collectivity, 34 workload-dependent transformation, 35 equivalence overhead. These are engineering impressions, not new theorems.

## 070–072-P — Persistence is not restoration
Mass remained conserved while shape recovery failed at larger perturbations. Two interacting waves failed a fixed-position recovery criterion; identity may require a translation-aware contract, but the failed criterion must remain recorded. Landmark bounds guided exact navigation with far fewer expansions. Partial knowledge can be useful without pretending to be complete. Candidate principles 36 distinguish conservation, persistence and restoration; 37 distinguish intrinsic identity from spatial placement; 38 certified partial knowledge can guide exact computation. Established mathematics, no new theorem.

## 080-P — The right to remain unchanged
Hierarchical residuals preserved exact integer individuality in a supplied structured hierarchy, while reversible delta encoding doubled storage. A transformation's validity is distinct from its economy. Bounded expression enumeration rediscovered a familiar square; this is synthesis within a supplied grammar, not invention of mathematics. Native periodic terrain and Horner pilots suggest practical implementation paths, but checksum agreement is weaker than pointwise identity and conventional controls remain decisive. The strongest lesson of three epochs is that a mathematical system should be allowed to remain unchanged when transformation offers no benefit. Candidate principles 39 hierarchical individuality, 40 reversible does not imply economical, 41 bounded constructive discovery, 42 representation sovereignty (retain a valid form unless a verified alternative earns its cost). No new theorem or superior universal engine established. Next prioritize reproducible native implementation and matched controls rather than expanding the experiment count.

## 081-P — Repetition disciplines interpretation
The native polynomial advantage reversed on replay while implicit terrain retained its advantage. Exact pointwise checks strengthened the correctness evidence without establishing independent validity. A measured advantage belongs to its experimental conditions, not to an expression in isolation. Epoch V will explicitly investigate this distinction.

## 095-P — Cooperation is conditional
Combining implicit terrain and conditional updates won on one training fixture but failed to generalize. Conditional scans retain the cost of scanning and add branches. The mathematical relationship between optimizations is not necessarily multiplicative; it depends on implementation and workload. Candidate principle 43: compositional economy must be measured jointly, not inferred from isolated gains. Epoch V should select conventional, hybrid or DREM+ modes against strong controls, including the cost of selection itself. No new theorem or formal validation.

## Laptop replay — Mathematical context
The same native representation changed its performance advantage across hardware and repetitions. Hierarchical identity and certified bounds retained their numerical properties, while implicit terrain and forecasting showed conditional economy. This reinforces discernment: correctness can be invariant under a contract while computational value depends on context. No new mathematical law or formal performance validation follows from replay.

## 096-P — What counts as structure?

A shuffled landscape would keep exactly the histogram we measured. An observer walking across it could experience a different world at every step. Even a precise description of variation can forget the relationships a question depends on.

## 097-P — A familiar choice
An ordinary threshold already captured much of the benefit we hoped to discover. A fair test has to give familiar mathematics the same knowledge of the question.

## 098-P — The observer returns
A rule can leave most of a landscape unvisited. When the observer keeps returning, a stored answer becomes worthwhile. That changes how I read the old implicit terrain result.

## 099-P — A boundary of identity
One extra unit beyond the largest permitted residual breaks the promise of the representation. The fact itself remains perfectly intelligible.

## 100-P — Coming back
We recovered every height. We could still have forgotten the order in which the land changed. The checkpoint answers a question about the present.

## 101-P — Two local successes
The split expression could beat either rival in different circumstances. It never beat both together. Choosing which comparison to remember could manufacture an illusion of progress.

## 102-P — Refusal
A budget can make a slow answer the only admissible one. The experiment also exposed how easily a default refusal can masquerade as an intelligent decision.

## 103-P — Agreement
The trained policy rediscovered the choices of a simple threshold here. What would it take for learning to earn its place? A case where the simpler rule makes a consequential mistake.

## 104-P — Hesitation
Waiting steadied the response to alternating demand. It also delayed a useful decision on a rising workload. Restraint has a cost even when no switch occurs.

## 105-P — A prediction without a challenge
Three correct forecasts sound impressive until one notices that the same answer worked every time. A convincing test needs a reason to change one's mind.

## 106-P — Individuality
The last bit of a residual can distinguish neighbors. Recovering it through several levels preserved individuality but offered no evidence that the hierarchy itself explained the difference.

## 107-P — Shared meaning
Two components agreed on the word size and initially disagreed about which terms were already included. That small failure made the abstract concern about identity tangible.

## 108-P — Apparent stability
The selector survived the chosen disturbances largely by remaining conventional. A more searching counterexample would change future demand while holding the first observations identical.

## 109-P — Cooperation revisited
The ring produces collective motion from neighbor interactions. Our observation policy sees costs, yet knows very little about that motion. Speculation only, an observer in another field might likewise preserve a pattern while missing which individual changes produced it.

## 110-P — What the observer owes the world

We began with the thought that a shape might be heard in its frequencies. I still find it striking that moving the frequencies off a fixed grid could make a difficult signal easy to describe. Somewhere in the work of finding that description, however, we spent much more time than the description itself suggested. This epoch returned to that original surprise in a different form. A table of heights took time to build and then became useful simply because an observer kept asking.

The final selector chose an ordinary dense table twice. In both worlds the choice made sense, and in neither did the machinery of choosing earn a measurable advantage. That is an uncomfortable outcome for a project devoted to transformation. It also gives us a concrete way to recognize a successful act of restraint. We can name the alternative we declined, the observations we promised to preserve and the evidence that would change our minds.

There are at least two meanings of individuality in these experiments. A residual preserves the detail that distinguishes one cell from another. A history distinguishes two cells that arrived at the same height by different routes. Our checkpoint keeps the first distinction and gives up the second. The ring adds another complication. A neighbor can carry the consequence of an earlier difference after the local state has changed. Collective motion can emerge from those exchanges, but the rules of exchange were ours. Nothing here explains physical emergence.

I read the failed wave restoration test differently now. A fixed observer and a moving observer could disagree about what returned. Changing the observer after seeing the failure would answer another question. Likewise the two independent calculations at the end of this epoch agreed about every requested value. Agreement cannot tell us what an unasked question would have revealed.

Speculation beyond computation. A map, a biography and a scientific model each choose which distinctions will survive retelling. Perhaps an honest description should say what it permits us to forget. Mathematics gives us a rare opportunity to test a small part of that promise exactly. The next question is whether we can recognize a worthwhile change of description before we have paid for both.

## Restart 096-P — The neighborhood
We shuffled the same facts and almost all the visible order disappeared. A question about a single cell sampled uniformly would have missed the change. A question about two neighbors made it obvious. Observation can determine which relationships a description needs to remember.

## Restart 097-P — How much is a return visit worth?
The same number of visits justified a table in one world and wasted effort in another. My earlier emphasis on how often we ask a question left out how much thinking each answer requires.

## Restart 098-P — A shared past
The matching streams let two implementations encounter precisely the same events. The explicit residual still lost here. A useful account of individuality can add work each time an observer asks to see the whole.

## Restart 099-P — The missing unit
A single unit can vanish in a large floating sum even when the same cancellation is harmless in integer algebra. The machine's idea of equality deserves an explicit place in the question.

## Restart 100-P — A moment preserved
Recovering every cell still leaves us unable to say which change arrived first. For a question about responsibility or cause, that missing order could be the central fact. This is an analogy, not a claim about the simulated world.

## Restart 101-P — Symmetry in a diagram
The two cuts of one sum look interchangeable on paper. Rebuilding an inexpensive term and rebuilding an expensive one make very different demands. Commutativity alone says little about which facts to store.

## Restart 102-P — A meaningful refusal
This time we showed the policy saying yes before removing a single byte. Seeing it change its answer made the earlier all-refusal test much less persuasive.

## Restart 103-P — Familiar answers
Training found a distinction between expensive and cheap mixing. The clustered test used expensive mixing throughout, so agreement there cannot tell us whether that extra distinction helped.

## Restart 104-P — The same beginning
Two histories began with the same evidence. One rewarded early commitment and the other punished it. An observer with only that beginning could reasonably make the same choice in both. Judging the choice solely by its outcome forgets what was knowable then.

## Restart 105-P — A useful mistake
This time the sign changed. The prediction still missed the case just before the change. We had learned what happened at two distant workloads and supplied our own boundary between them. The measurements exposed the assumption hidden in that boundary.

## Restart 106-P — Unfolding
Recovering the same residual through several levels reminds me of the expanded harmonics in 002. A longer explanation can preserve a fact perfectly while doing little to help someone find it.

## Restart 107-P — Crossing a boundary
The asymmetric values crossed the interface intact. The trouble in the previous pass was who had already done the addition. Sharing a number requires sharing a description of the work represented by that number.

## Restart 108-P — The burst
An unusually busy beginning can justify an investment in a future that never arrives. Even the static selector knew the full request count here. Its error came from the coarse categories we gave it.

## Restart 109-P — Similar totals
The two mixed worlds requested the same number of observations. Their order differed, and the switching penalties were far apart. Their addresses and seeds also differed. To credit order alone we would need a cleaner pair.

## Restart 110-P — What changed when we asked again?

The first pass left a question I could not answer. Was our forecast right because it understood the work, or because it kept saying the same thing? This time the preferred answer did change. The predictor changed its mind too early. That single mistake taught me more about its limits than the earlier string of correct answers.

The opening pair is worth remembering alongside the final pair. The same number of cells of each kind could describe a set of bands or a scattered field. We found a way to tell them apart by inspecting neighbors. Then our selector made its decisions without that information. It would be tempting to call locality the missing ingredient. We have yet to show that paying to measure it changes a useful decision. A distinction can be real and still have little value for a particular observer.

The agents carry the effects of neighbors forward. Our independent arithmetic recovered each requested value. A question about which neighbor mattered most would require a different record. I keep coming back to the gap between preserving an answer and preserving an explanation.

Speculation. When two people describe the same history, one might keep the sequence and another the totals. They may agree on every total and disagree on what was possible along the way. The quiet and busy endings in 104 give us a modest way to study that difference without pretending our simulation explains human judgment.

For now the honest result is a boundary we can observe more reliably than we can predict. I would like the next experiment to ask how much evidence a decision needs, and whether gathering it is worth the delay.

## 111-P — Two meanings of nearby

We asked how often two questions in succession took us to the same small neighborhood. In one final trace the answer changed from 56 pairs to one when we shuffled the questions. We still visited exactly 427 blocks. The observation was sensitive, reproducible and almost beside the point for a cache that never forgot a block.

That changes how I understand the bands in 096. A difference can be easy to see because we chose a question especially good at revealing it. Whether the answer helps depends on what the next operation remembers. A traveler with a small bag might care deeply about the order of visits. A clerk marking every place on a permanent register might care only how many different places there were. That analogy suggests a test with limited memory.

The most useful surprise was what happened when we gave the decision its information for free. It still chose badly whenever we forced the change. Searching for a cheaper way to ask the same question would have missed the problem.

## 112-P — Returning after forgetting

In 111 we changed the order of the questions and the number of places visited stayed fixed. This time we kept even the number of neighboring matches fixed. The smaller cache still had to fill four times as often. We had to ask what happened between a visit and a return.

There were two different kinds of memory in the experiment. The map could survive a change in the values because it described where to look. A remembered answer could become wrong while the map remained entirely useful. I find that distinction more interesting than the saving itself. It gives a precise meaning to the question of what survives a change.

We also got better at counting the places visited. That more accurate answer could not distinguish the cheap journey from the expensive one. The temptation now is to invent a cleverer prediction. First I want to know why we are paying to translate addresses when the fastest method can work directly with the names it already has.

Speculation. A person may remember how to find an answer long after the answer has changed. The simulation gives a modest example of that distinction. It says nothing about the mechanism of human memory.

## 113-P — When every answer is eventually needed

I expected a benefit from waiting when only one cell in a group mattered. We calculated one value where the eager path calculated sixteen. What caught my attention was the case where all sixteen mattered. Waiting still helped, even though by the end we had calculated every one of them.

A count of completed calculations leaves out their order and what happens between calculating and using a value. That omission now seems as consequential as the missing intervals between visits in 112. I do not yet know which detail of the implementation explains the timing. The next experiment should keep the question small enough that we can change one detail at a time.

The arithmetic address change also surprised me. On paper we added steps to finding a cell. In this program that path ran a little faster than the simplest logical block path. The result gives me a reason to be careful when I describe one expression as simpler. I can count the symbols on a page much more confidently than I can predict what the machine will do with them.

Speculation. Two explanations can eventually supply the same facts, yet one may be easier to follow because each fact arrives when the reader can use it. That is a question about attention worth keeping separate from what we measured here.

## 114-P — The machine's version of a multiplication

Last time we wondered whether waiting to calculate a value helped because we could use it straight away. We now have some evidence for that smaller idea. Asking the program to read the value back after storing it took extra time. But it would have been easy to make that observation carry too much of the explanation.

What changed my mind was seeing the two ways a multiplication appeared in the compiled program. In one place I could point to a multiply instruction. In another I had to follow a sequence of shifts, additions and subtractions acting on several numbers together. The same mathematical word had received two very different translations. Changing which translation the compiler could use reversed the outcome of the experiment.

We began this project wondering what relationships a change of mathematical expression could reveal. Here we held the expression still and changed the process that interprets it. That gives us a practical reason to keep the interpreter in our description of the experiment. There is no need to infer a new mathematical law from this. I would like to change just the multiplication next and see how much of the reversal survives.
