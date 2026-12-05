# ALT-005 · Quartic contact audit for Torus Reef

ALT-004 showed that conservative primitive rejection preserved the existing marcher's image. The hypothesis here is that the marcher's shared step budget and hit tolerance can still cause missed contacts, silhouette expansion, or incorrect first-hit depth. This study compares it against a separate polynomial intersection method. Partitioning a polynomial at derivative roots is established in graphics. This implementation uses bisection on the monotonic intervals rather than the bracketed Newton method used in Yuksel's solver. [ALT-004](REEF_BOUNDING.md), [High-Performance Polynomial Root Finding for Graphics](https://doi.org/10.1145/3543865)

For a torus of major radius `R`, tube radius `r`, unit axis `a`, and local point `p`, the implicit equation is

```text
(dot(p,p) + R² - r²)² - 4R²(dot(p,p) - dot(p,a)²) = 0
```

Substituting a ray gives a quartic. The solver clips each ray to a padded bounding sphere and shifts the polynomial origin to its closest approach to the torus center. Recursive derivative roots divide the interval into monotonic pieces. Sign changes are refined by 42 bisections. Near-zero critical points retain repeated roots. For the union, a candidate root strictly inside another torus is hidden. The first exposed root supplies the color and depth. The predicate uses a finite tolerance and double precision, so extremely close crossings or near tangencies can remain ambiguous.

Enter Torus Reef with `./build/dre_chamber --portal-experiment 56` and press **J** to toggle the quartic view. **B** still toggles bounded marching. The quartic Work view counts primitive quartics solved. The marcher counts distance evaluations, so the heat map units differ.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-contacts
```

The benchmark takes three passes of 24 measured frames after five warmup frames at 320×180. It tests the fixed spawn view, the ALT-004 exterior route sampled at 24 ticks, and a full yaw sweep starting inside the first tube. The middle pass reverses traversal order. The per-frame timer includes rendering both shaded color and reciprocal depth, with camera setup, checksums, depth comparisons and presentation outside the interval. The probe records coverage disagreements and view-space Z errors on mutually covered samples. The quartic renderer uses fixed-size local root arrays and the existing 352-byte torus table. The probe has one color and two depth buffers totaling 691,200 bytes, plus up to 11,059,200 bytes reserved for depth errors, excluded from renderer timing.


## Results on the Core i5 M 520

GCC 16.2.1 compiled the C++20 Release renderer with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1 on Linux 7.2.14-arch1-1 with 7.55 GiB RAM, turbo enabled, and the `schedutil` governor. Whole-process counts were 52.36 billion user cycles and 39.10 billion user instructions, including both renderers and the audit. [Raw paired results](results/ALT-005-M520.csv)

| Workload | Renderer | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | Full | 17.47–17.87 | 20.21–24.30 | 20.38–25.84 |
| Fixed | Quartic | 20.04–20.32 | 21.18–32.06 | 23.86–48.62 |
| Moving | Full | 17.42–17.51 | 17.87–19.18 | 19.84–20.09 |
| Moving | Quartic | 19.78–20.10 | 20.42–22.84 | 23.20–23.76 |
| Interior | Full | 31.21–31.85 | 35.78–36.23 | 36.16–36.50 |
| Interior | Quartic | 78.05–95.91 | 134.05–146.84 | 138.08–148.32 |

Depth sequence hashes and error statistics were identical across repeats. Coverage counts describe pixel samples summed over all 24 frames. The 384 fixed-view marcher-only samples correspond to 16 pixels per frame.

| Workload | Quartic only | Marcher only | Shared coverage | Mean absolute Z error | p99 Z error | Max Z error | Z error above 0.1 |
|---|---:|---:|---:|---:|---:|---:|---:|
| Fixed | 0 | 384 | 95,208 | 0.00230 | 0.01082 | 0.64680 | 144 |
| Moving | 82 | 394 | 94,705 | 0.00369 | 0.01096 | 4.97805 | 144 |
| Interior | 0 | 0 | 1,382,400 | 0.00062 | 0.00136 | 0.40746 | 536 |

The shared-contact errors were usually small. The 4.98-unit moving outlier shows why matching coverage alone can hide a substantial depth disagreement. The quartic pass exposed missing contacts and extra coverage relative to its computed zero set. The aggregate comparison leaves unresolved which disagreements came from step exhaustion, tolerance, or a different first contact. It also leaves per-frame silhouette flicker unmeasured. The quartic path was slower in every pair, especially with the camera inside a tube. It remains an inspection mode and full marching stays the default.

## Validation

Release passed 49/49. Headless Debug and ASan/UBSan each passed 40/40. The focused geometry check was repeated after adding two tangency cases. It verifies analytical tube entry, exit, the repeated root at an outer tangent, and a nearby miss. Leak detection was disabled. The X11 walkthrough entered Torus Reef with `--portal-experiment 56 --size 640x360` and verified that **J** switched the HUD and rendered image, then restored the original shaded frame.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
