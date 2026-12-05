# ALT-015 · Apollonius Vault

Apollonius Vault is a separate CPU rendering experiment. Twelve colored point sites divide a bounded volume into cells. A point belongs to the site minimizing squared Euclidean distance divided by the site's squared weight. Unequal weights produce spherical bisectors, while equal weights give planes. The engine stores sites and evaluates the interfaces at ray time. Multiplicatively weighted Voronoi diagrams are established geometry. The experiment tests a CPU first-contact renderer for their three-dimensional interfaces. [Aurenhammer and Edelsbrunner](https://doi.org/10.1016/0031-3203%2884%2990064-5), [Approximating Multiplicatively Weighted Voronoi Diagrams](https://drops.dagstuhl.de/entities/document/10.4230/LIPIcs.SoCG.2024.62)

The hypothesis is that solving the first ownership change analytically is both cheaper and more reliable than taking regular point samples. Each ray is clipped to the display sphere. At the interval entry, the renderer evaluates the weighted scores and finds the owner. Along the ray, the score difference between a competing site and that owner is quadratic. The nearest descending root over all competitors is the first ownership change. A linear case handles equal weights. Tangencies alone do not change owners. The gradient of the score difference gives the wall normal, and a third-site score gives brighter seams where more cells approach the interface. The outer clipping sphere limits the display and contributes no rendered surface.

The matched sampled control classifies points at intervals of at most 0.15 units, then bisects the first detected owner change 24 times. The control can miss a transient cell if the original owner returns between sample points, or bracket a later transition when more than one occurs in a step. Focused tests use analytically known midpoint, spherical entry and exit, exact tangent and thin-cell cases. Timing compares the same fixture, draw distance, shading, and view, with coverage and depth differences reported separately.

## In the World Lab

Select **ALT-015 Apollonius Vault** under Scene and walk through the portal, or stage it with `./build/dre_chamber --portal-experiment 58`. Inside the experimental engines, **4** selects the Vault. **C** switches between analytic and sampled contacts, **F10** cycles the six diagnostics, **R** resets the camera and **Esc** returns to the hub. The Work view shows site and competitor queries. The shaded mode uses a surface-lighting approximation with bright cell junctions.

**B** toggles ALT-016's Bounded solver. It uses Bernstein coefficients to rule out competing sites before root solving, with exact color and depth on the measured routes. [Bounded solver results](VAULT_BERNSTEIN.md)

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --vault
```

Each fixed or moving run measures 24 frames at 320×180 after five warmups. The moving path oscillates laterally and in pitch-free yaw and travels 5.6 units toward the field before returning. Three passes reverse traversal order in the middle. The frame timer includes both output planes and excludes camera setup, image checksums, comparisons and presentation. The report includes coverage disagreement, depth error at shared hits, and changes in disagreement between adjacent frames.

The scene uses 12 site records totaling 672 bytes and 460,800 bytes of color and depth payload. Both kernels use bounded scalar state without heap scratch. The benchmark keeps a second depth plane, one byte per pixel of coverage-disagreement state, and a reserved error buffer outside timed rendering.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1 on Linux 7.2.14-arch1-1 with 7.55 GiB RAM, turbo enabled, and the `schedutil` governor. Aggregate process counters recorded 52.44 billion user cycles and 81.29 billion user instructions, including both renderers, warmups and validation. [Raw measurements](results/ALT-015-M520.csv)

| Workload | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | Analytic | 14.33–14.64 | 16.59–18.29 | 17.17–18.79 |
| Fixed | Sampled | 65.19–66.25 | 70.25–79.33 | 72.34–90.55 |
| Moving | Analytic | 27.02–28.15 | 30.75–34.59 | 32.63–42.01 |
| Moving | Sampled | 115.11–121.93 | 145.75–165.50 | 150.10–167.72 |

Analytic median was 4.14–4.55× faster than the sampled control across the six pairs. Both modes had identical pixel coverage and coverage transitions on these routes. Fixed-view color hashes matched. Moving color and depth hashes differed. Moving p99 view-space Z disagreement was about 0.00000010 units, while the maximum was 1.02666 units. All work counts, error statistics and hashes reproduced across passes.

A denser direct-score check inspected the largest disagreement at frame 21, pixel (107, 118). Forward samples spaced by 0.0001 world units bracketed the first change between ray distances 5.09849 and 5.09859. The analytic solver returned 5.09854 and the regular sampled path chose a later contact at 6.19800. The benchmark therefore supports the hypothesis on this fixture. The sampled control's thin-cell blind spot is also covered by a separate two-site regression.

The fixed and moving runs used 20.05 million and 36.24 million analytic queries per pass, versus 287.06 million and 481.95 million sampled queries. A quadratic competitor test and a sampled site score have different costs. Query counts describe each method's work and do not substitute for the timing. The benchmark covers one site layout, two routes and one CPU. Dense sampling can still miss sufficiently thin cells, and floating-point root classification near degenerate contacts remains a limitation. Moving p95 remained above the 16.67 ms frame budget.

## Validation

Release passed 50/50, including a software-rendered Vault portal preview. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. An X11 walkthrough crossed into the Vault, used **C** to switch contact modes, selected Wire with **F10**, switched away and back with the engine keys, and returned to the hub with **Esc**.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
