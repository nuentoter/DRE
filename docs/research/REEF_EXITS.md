# ALT-007 · Guarding interior exits in Torus Reef

ALT-006 corrected exterior coverage errors with a selective quartic fallback. Its interior sweep retained 536 samples with first-contact depth error above 0.1 view-space units. The hypothesis here is that a short forward probe of the union catches false exits while sending only a fraction of interior rays to the quartic solver. The existing Hybrid path is the performance control. The independent quartic intersection from ALT-005 supplies the numerical reference. The minimum of component signed distances describes the union's sign but can underestimate distance to its boundary inside overlapping solids. [ALT-006](REEF_HYBRID.md), [Hart's sphere tracing paper, §2.5](https://graphics.stanford.edu/courses/cs348b-20-spring-content/uploads/hart.pdf), [Constructive Solid Geometry on Neural Signed Distance Fields](https://www.cs.columbia.edu/~silviasellan/pdf/papers/csg-sdf.pdf)

A diagnostic pass over the original interior sweep inspected the normal and forward occupancy at the 536 large-error contacts. At 314, the selected normal pointed forward but the ray remained inside the union 0.012 world units farther along. At the other 222, the normal pointed back along the ray. In one reproduced ray the marcher stopped at distance 0.3074 and the exposed quartic crossing was at 0.7121. These distances are along the ray, before projection to view-space Z.

Guarded mode keeps Hybrid's grazing and exhaustion triggers. For a tentative hit with negative signed distance, it retries from the original ray origin if the normal points against the ray or if the union still contains a point 0.012 units beyond the tentative hit. The probe is a heuristic. At the grazing cutoff of 0.20, the linear estimate for crossing the marcher's 0.0015 hit tolerance is 0.0075 units. The extra distance provides margin, and the quartic solver decides the actual first exposed root. A thin gap between components can trip the guard unnecessarily. A single probe also leaves the possibility of missed cases.

Open `./build/dre_chamber --portal-experiment 56`, walk through the wall, and press **I** to toggle the exit guard. The HUD labels the mode **Guarded** and reports quartic fallbacks. **G** still selects the previous Hybrid mode.

## Reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build --target dre_chamber dre_geometry_lab_bench
taskset -c 1 perf stat -x, -e cycles:u,instructions:u -- ./build/dre_geometry_lab_bench --reef-exits
```

Each workload uses 24 measured frames at 320×180 after five warmups. The fixed, moving and interior workloads match ALT-006. The additional interior-offset route adds a periodic position change of up to 0.06 units in X, 0.055 in Y and 0.05 in Z. The camera also pitches by up to 0.21 radians and starts its yaw sweep 0.11 radians from the original camera. The probe distance was selected using the original interior route. The offset route was added to check whether the same setting works at unsampled viewpoints in the same tube.

Three passes reverse render order in the middle pass. Timed frames write shaded color and reciprocal depth. The timer excludes camera setup, comparison, hashing, output and presentation. The CSV uses the `traversal` column to identify the marched mode measured in the `full_*` columns. Comparison measures coverage disagreement, per-pixel coverage changes between frames and absolute view-space Z error on shared hits. The candidate adds a point-in-union test and uses the same 352-byte torus table, 460,800 bytes of frame output and fixed-size fallback storage as Hybrid. The validation buffers are outside the timed renderer.


## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Whole-process counters recorded 174.12 billion user cycles and 133.81 billion user instructions across all renders, warmups and validation. [Raw paired runs](results/ALT-007-M520.csv)

| Workload | Renderer | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | Hybrid | 18.36–18.40 | 18.98–19.31 | 19.16–21.23 |
| Fixed | Guarded | 18.35–20.79 | 19.55–22.91 | 21.14–24.14 |
| Moving | Hybrid | 18.32–18.62 | 20.49–21.26 | 21.10–22.36 |
| Moving | Guarded | 18.23–18.38 | 18.71–20.10 | 20.61–21.32 |
| Interior | Hybrid | 31.65–32.11 | 35.60–38.65 | 35.96–38.96 |
| Interior | Guarded | 32.81–32.91 | 35.76–41.48 | 35.88–41.52 |
| Interior-Offset | Hybrid | 33.40–33.44 | 37.31–39.56 | 39.30–40.63 |
| Interior-Offset | Guarded | 33.65–34.73 | 38.00–40.33 | 38.07–42.07 |

| Interior workload | Hybrid errors above 0.1 | Guarded errors above 0.1 | Hybrid max Z error | Guarded max Z error | Guarded quartic fallbacks |
|---|---:|---:|---:|---:|---:|
| Original sweep | 536 | 0 | 0.40746 | 0.00156 | 4,206 |
| Offset sweep | 707 | 0 | 0.38165 | 0.00212 | 4,712 |

The guard eliminated the large errors on both interior routes while calling the quartic solver on 0.30–0.34% of the 1,382,400 rays in each run. View-space Z mean absolute error fell from 0.000622 to 0.000477 in the original sweep and from 0.000771 to 0.000606 in the offset sweep. Both variants exactly matched the quartic reference's coverage and per-pixel coverage transitions. Fixed and moving exterior depth sequence hashes matched Hybrid, and sample counts, error metrics and hashes reproduced across all passes.

Guarded median exceeded Hybrid in each interior pair. Its original sweep p95 was 35.76–41.48 ms. These runs support the exit check as an optional quality mode. The two interior routes share the same reef geometry, and a single lookahead distance leaves configurations and subpixel-scale gaps untested. The study measures depth accuracy and coverage transitions, with depth and color flicker outside its scope.

## Validation

Release passed 49/49 and headless Debug and ASan/UBSan each passed 40/40. Leak detection was disabled. The focused checks also passed after tightening the interior regression assertion. The regression reproduces a buried tentative exit and verifies that Guarded falls back to the same depth as the quartic reference. An X11 walkthrough entered Torus Reef, selected Guarded with **I**, and confirmed that toggling back restored the original shaded frame.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
