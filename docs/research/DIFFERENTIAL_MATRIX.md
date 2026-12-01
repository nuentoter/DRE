# Differential work across DRE renderers

This matrix tracks where an update can skip work and what invalidates the result. The raster, HYPER, and CMR implementations use different proof conditions even when their reuse patterns match.

| Layer and operation | World Lab raster | HYPER | CMR | Transfer and invalidation |
| --- | --- | --- | --- | --- |
| Input normalization | Flat now resolves to full-rate dispatch | Mesh key omits irrelevant view parameters | Fold uniform phase and bypass zero harmonics | Normalize effective inputs before cache lookup. Preserve authored preferences. Test combined inputs with exact checksums. |
| Local transform and projection | Static projection cache keys on scene and camera | Transform in 4D, then section or project | Local ray transforms and camera ray setup | Share camera basis and lifetime policy. A changed viewport or pose invalidates projected data. Display camera changes leave a HYPER mesh valid. |
| Geometry generation | Decorative relief changes scene revision | Retained mesh uses geometry, rotation and W | Field coefficients and conservative bounds use materialized shape parameters | Track the geometry revision separately from placement and presentation. Advance animation independently where support bounds stay valid. |
| Spatial rejection | Depth acceptance, clip bounds, regional replay | Candidate cell intersection plus raster rejection | BVH boxes and directional field derivative bounds | Share bound storage and update patterns only after checking each domain's exclusion condition. A projected depth bound cannot stand in for a 4D slice or a field interval. |
| Material and field evaluation | Textured fragments can share 2×2 samples | Explicit mesh materials pass through raster work | One harmonic result can feed geometry and material. The phase table reuses a periodic basis for steps. | Reuse only factors whose inputs are invariant. Material error and hit accuracy have separate acceptance criteria. |
| Retained output | Exact-frame reuse and static backdrop replay | A retained mesh still enters raster work | Exact-frame reuse and retained field preparation | Share frame eligibility bookkeeping first. Partial replay also needs proof of pixel/depth ownership and a conservative dirty region. |
| Worker dispatch | Serial, row bands and geometry layers | Uses the raster backend after mesh work | Row ranges with independently evaluated rays | Evaluate reusable worker scheduling across both CPU backends. Tune work partitioning per backend and compare CPU and wall time at equal output. |
| Observability and proof | Color, depth, work and memory counters | Geometry and image checksums | Residual, coverage, crossings, steps and image error | Standardize measurements. Keep each backend's numerical oracle. A matching color checksum alone does not certify equal geometry. |

The first shared efficiency to generalize is effective-input canonicalization. It prevents semantically identical settings from building different plans or sending work down different dispatch paths. The second is separating prepared-scene identity from the output frame key. Verify these with four workload changes independently. Hold all inputs, change only the camera, edit a cosmetic control, and then change actual geometry. A shared worker pool is a separate experiment with scheduling, lifecycle and tail-time acceptance criteria.

## LAB-005 Top 5 preset retest and settings triage

Two opposite-order passes on the Core i5 M 520 used the open-wall lab fixture and five profiles selected on the physical console. Each case used 20 measured render calls after eight warmups. The moving camera samples the six-second route every 18 ticks. The fixed camera still renders changing scene state. Native Detail is represented by retained backdrop at fixed view and its layered fallback on the route. Timings exclude SDL, output scaling, hit testing, full-frame reuse and setup. In-game presented FPS will depend on those costs and the destination's contents. Hardware counters were not collected. Hardware, compiler and Release flags match LAB-004. This test uses the current lab geometry under a different sampling cadence from LAB-004.

```sh
python3 research/experiments/lab_preset_matrix.py ./build/dre_chamber_bench
python3 research/experiments/lab_preset_matrix.py ./build/dre_chamber_bench --flat-only
```

| Profile | Internal scale and geometry | Moving median ms | Fixed median ms | Role |
| --- | --- | ---: | ---: | --- |
| Native Detail | 100%, high relief | 44.92–56.27 | 5.92–7.07 | Held view and maximum native detail |
| Native Motion | 100%, medium relief | 29.08–38.72 | 40.75–61.33 | Native sampling while walking |
| Balanced | 75%, medium relief | 24.76–28.49 | 27.94–35.45 | Middle scale in both moving passes |
| Scene Detail | 50%, high relief | 15.60–20.69 | 22.57–24.08 | High relief at reduced pixel cost |
| Max FPS | 50%, low relief | 11.08–19.08 | 14.01–58.14 | Low relief and smaller working set |

Scene Detail and Max FPS exchanged the moving lead. The broad fixed range for Max FPS makes a universal order unsupported. All five profiles stay selectable for their distinct scale, relief and memory trade-offs.

| Setting or overlap | Evidence on the 75% moving fixture | Group and disposition |
| --- | --- | --- |
| Flat + Full, Adaptive or Coarse | Same color and depth before the change. Non-full requests through Bands previously fell back to serial. | **Collapsed at dispatch.** All rates use the requested parallel path when eligible. The lab marks the rate inapplicable and preserves the preference for textured materials. A preference-only edit also keeps an otherwise valid held frame. |
| Adaptive or Coarse + Authored | Each Bands request exactly matched the corresponding serial path and missed the parallel full-rate admission condition. Both were slower than the Balanced control in both passes. | **Research control.** Keep for pixel sharing experiments and expose the active fallback before ranking this group elsewhere. |
| Scalar GGX and GGX Mul | Color and depth checksums matched. GGX Mul ran slower in both passes. Other angled fixtures permit a small color difference. | **Consolidation candidate.** Favor scalar GGX in everyday comparisons. Keep Mul available for numerical and future CPU comparisons. |
| GGX LUT | Changed color and showed no consistent timing gain. | **Research control.** Lookup evaluation needs a use case with repeatable benefit across lighting conditions. |
| Reflect, Satin and Band shine | Distinct colors and preserved depth. | **Art choices.** Compare appearance separately from performance and keep them outside throughput rankings. |
| Authored, Stone and Flat textures | Distinct colors with equal depth. Layered Flat had lower medians than Layered Authored in both passes. | **Keep.** Flat is a useful style and workload reduction. |
| Serial, row bands, layers and retained backdrop | Equal color and depth at matched raster inputs on this fixture, with different scheduling, storage and admissible views. | **Keep automatic dispatch and explicit research controls.** Native Detail strongly favors retained backdrop on the fixed workload. |

After normalization, the three Flat rates on Bands produced identical color, depth, submitted faces, samples tested and payload in both passes. Their wall-clock timings still varied substantially, even though the commands dispatched the same work. The raw data includes renderer memory, p95 and p99 for both stages. With 20 samples, p95 and p99 are near the upper tail. [Preset and settings CSV](results/LAB-005-M520.csv)

For CMR, keep compiled recurrence and exact frame reuse as the everyday paths. Direct trigonometry, local-space stepping, slope refinement and the new phase table serve specific research comparisons. Retain HYPER’s cache toggle as the exact control for moving versus held slices. Shader variants that change detail or appearance need a quality comparison before a speed ranking.

## Compact phase experiments

Kaluza's reduction and Klein's periodic extra coordinate motivate testing which quantities can be expressed on one phase circle. The proposals below are DRE rendering experiments derived from that mathematical structure. The lookup, interpolation, Taylor bounds and gauge transformations are established techniques. [Kaluza’s 1921 paper](https://arxiv.org/abs/1803.08616) [Klein’s 1926 paper](https://doi.org/10.34663/9783945561317-10)

| Approach | Proposed reusable work | Control and acceptance check |
| --- | --- | --- |
| One compact phase lookup for multiple fields | Tabulate a normalized Fourier series once per active integer count. Reuse it across primitive shapes, amplitudes, positions and times. Use a lower bound for traversal and evaluate near contacts exactly. | **Implemented.** Recurrence evaluates every step. Compare cost, coverage, reciprocal depth and exhaustion. |
| Bounded differential updates on the circle | Retain a value and slope and advance by the local phase difference. Bound the remainder by the second derivative and phase displacement. Use the bound to decide if a tile or ray segment must be recomputed. | **Candidate.** Compare against full phase evaluation and the phase table. Cross the periodic seam and reverse time. Measure accepted reuse as a function of phase change. |
| Phase transport between overlapping charts | For a connection written as `dθ + A`, shift local origin by `θ′=θ+χ` and use `A′=A−dχ`. A matching coefficient rotation preserves a local Fourier sample. Test whether neighboring chart origins can share a basis and invalidate only changes that affect transport. | **Candidate.** A closed loop with zero curvature should return the same phase up to the period. Compare a field with nonzero loop integral against direct transport and verify seam continuity before benchmarking. |

### CMR-PERF-005 Periodic phase table

The prototype uses 1,024 linear intervals and one repeated endpoint. When `H(u)=Σ cos(nu+φₙ)/n²`, the normalized second derivative is bounded by the number of retained terms. The interpolation error is therefore bounded by `N Δu²/8`, plus an engineering margin for floating-point reduction and evaluation. The renderer subtracts the amplitude-scaled bound before using the residual in its normal conservative step rule. Exact field evaluation still determines near contacts, normals and shading. Out-of-range phase addresses, fractional adaptive cutoffs, and folded fields bypass the table. The normalized series is shared by fields with the matching count. It adds 8,208 bytes per renderer in this build.

Select **Render → Field Evaluator → Compiled Phase**. The HUD's **LUT** counter reports how many steps used the table. The mode is opt-in and CMR6 saves the choice. Compiled World remains the default. The tests check interpolated samples on both sides of the periodic seam and compare a traced fixture hit with recurrence.

Two passes at 160×90 and 320×180 use 24 frames, five warmups, two workers, a deterministic camera and phase sweep, and the existing CMR surface tolerance. K-001 uses four harmonics and K-008 uses 24, both with 160 steps. Timing includes per-frame preparation and traversal. Warmed timing excludes first table construction. Cold preparation is recorded separately. Image comparison and output are excluded from timing. Machine, compiler and Release flags match earlier CMR tests. Hardware counters were not collected.

```sh
./build/dre_cmr_bench 160 90 24 5 --phase-table
./build/dre_cmr_bench 320 180 24 5 --phase-table
```

| Workload | Recurrence median ms | Phase table median ms | Coverage disagreements in 24 frames |
| --- | ---: | ---: | ---: |
| K-001, 160×90 | 6.86–7.04 | 6.21–6.21 | 0 |
| K-001, 320×180 | 25.28–25.45 | 25.79–30.39 | 0 |
| K-008, 160×90 | 15.34–15.63 | 10.28–11.75 | 0 |
| K-008, 320×180 | 54.68–59.26 | 41.36–46.68 | 0 |

The high-harmonic gallery improved by about 15–34% in paired median times. Approximately 82% of its samples used the table. Mean color error stayed below 0.0006 levels per channel. At 160×90 the table produced two additional exhausted queries and a sparse reciprocal-depth outlier. The four-harmonic sphere had mixed timing. This work supports count-dependent use and continued fidelity checks at grazing silhouettes. It does not establish a general benefit at all detail levels. [Phase table timings and image errors](results/CMR-PERF-005-M520.csv)
