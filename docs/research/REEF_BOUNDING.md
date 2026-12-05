# ALT-004 · Conservative primitive pruning in Torus Reef

The hypothesis is that rejecting torus distance evaluations with an enclosing sphere saves more time than the bound costs. The control evaluates all four torus distances in scene order at every marching step. The candidate checks a bound before evaluating each distance. Bounding-volume rejection is established practice. More elaborate methods build region-specific CSG trees or derive smaller volumes from the field itself. This experiment uses the four existing analytic tori and a simple per-query test. [Lipschitz Pruning](https://doi.org/10.1111/cgf.70057), [Sphere Carving](https://h-schott.github.io/p/spherecarving/)

A torus of major radius `R` and tube radius `r` fits in a sphere of radius `R+r`. Outside that sphere, distance to the sphere bounds distance to the torus from below. For the current winning signed distance `d`, the candidate skips a torus when squared center distance exceeds `(R+r+max(d,0)+1e-9)²`. Clamping at zero keeps the test valid when the winning distance is negative. An outward margin preserves near ties. Both kernels visit primitives in the same order and use the same starting interval, march limit, hit tolerance, and shading.

Walk through the Torus Reef portal with `./build/dre_chamber --portal-experiment 56`. Press **B** inside the reef to switch between Full and Bounded traversal. The HUD reports performed and skipped evaluations. The Work heat map intentionally reflects the performed count, so it can reveal where the two methods spend different amounts of work.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef
```

The shaded fixture renders 72 frames at 320×180 after eight warmup frames. The fixed view repeats the spawn camera. The moving view sweeps one sinusoidal loop with horizontal amplitude 1.4 units, vertical amplitude 0.35 units at double frequency, and yaw amplitude 0.12 radians. Three pairs per workload reverse candidate order in the middle pair. Both branches write color and reciprocal depth. The frame timer excludes camera setup, output comparison, checksums, and presentation. Each rendered frame is compared pixel by pixel with the previously captured full traversal. Process counters include that preparation and validation.

The renderer uses the original 352-byte torus table and 460,800-byte pair of output planes. The candidate adds a skipped-evaluation counter and local arithmetic with no added heap storage. The benchmark stores another 33,177,600 bytes for 72 control images and their depth planes outside the timed renderer.

## Results on the Core i5 M 520

GCC 16.2.1 compiled the C++20 Release renderer with `-O3 -DNDEBUG -ffp-contract=off`. The run used logical CPU 1, the `schedutil` governor, turbo enabled, 7.55 GiB RAM, and Linux 7.2.14-arch1-1. Whole-process counters recorded 54.89 billion user cycles and 38.03 billion user instructions across both traversal modes and both workloads. [Raw paired results](results/ALT-004-M520.csv)

| Workload | Pair | Traversal | Median ms | p95 ms | p99 ms |
|---|---:|---|---:|---:|---:|
| fixed | 1 | full | 17.48 | 18.67 | 19.98 |
| fixed | 1 | bounded | 16.19 | 16.83 | 19.59 |
| fixed | 2 | bounded | 16.24 | 19.12 | 20.59 |
| fixed | 2 | full | 17.66 | 21.43 | 21.57 |
| fixed | 3 | full | 17.45 | 18.46 | 20.51 |
| fixed | 3 | bounded | 16.21 | 19.04 | 19.32 |
| moving | 1 | full | 17.40 | 18.04 | 20.23 |
| moving | 1 | bounded | 16.17 | 16.88 | 19.55 |
| moving | 2 | bounded | 16.26 | 18.08 | 19.16 |
| moving | 2 | full | 19.13 | 21.59 | 22.67 |
| moving | 3 | full | 17.37 | 18.34 | 20.36 |
| moving | 3 | bounded | 16.21 | 17.62 | 19.11 |

Bounded traversal skipped 32.2% of torus evaluations in the fixed view and 32.1% on the moving route. The candidate lowered median by 7.1–8.1% in the fixed pairs and 6.7–15.0% in the moving pairs. Fixed-view p95 moved in both directions. Moving p95 improved in all three pairs and remained at 16.88–18.08 ms, above the 16.67 ms CPU frame budget. All shaded pixels, reciprocal depths, coverage counts, and sequence hashes matched. Performed plus skipped evaluations matched the full traversal's count in every pair.

The result supports primitive rejection on this four-torus fixture. The renderers share the original march limit and hit tolerance, so these comparisons cannot measure true surface contacts missed by both kernels. The test covers one CPU, one resolution, and a single scripted path. Full traversal remains the default.

## Validation

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san -R '^alternative_geometry_diagnostics$' --output-on-failure
```

Release passed 49/49 and headless Debug passed 40/40. The initial sanitizer sweep passed 39 of 40. The remaining check assumed every camera needed to prune a primitive. The corrected test permits an unpruned pose, requires exact accounting at each pose, and still requires the suite to exercise pruning. That test passed under ASan/UBSan after the correction. Leak detection was disabled. An X11 walkthrough entered Torus Reef through its portal and used **B** in both Shaded and Work views. The shaded scene pixels matched and the Work heat map changed.
