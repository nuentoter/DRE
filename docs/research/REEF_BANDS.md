# ALT-019 · Clip torus cap bands

The hypothesis is that a narrower bound near the top and bottom of a torus tube saves enough march steps to pay for interval construction. Always-on Annular is the control. The candidate adds conservative axial subdivision to the same sphere, slab, and cylinder bounds. This uses standard bounding-volume clipping. The comparison uses the existing Polynomial distance evaluation and guarded contact fallback, with the Quartic renderer as the numerical reference. [Annular traversal](REEF_ANNULAR.md) · [Cylinder clipping in PBRT](https://www.pbr-book.org/4ed/Shapes/Cylinders)

For padded tube radius `u`, the central band `|z| ≤ u/2` retains radial reach `u` on either side of the ring radius. In either cap, the cross-section inequality `(r − R)² + z² ≤ u²` limits radial reach to `sqrt(3) × u/2`. Each cap keeps the interval inside its outer cylinder and subtracts the interval inside its hole. Overlap and rounding margins preserve the band seams. The renderer merges the surviving intervals before marching. Nearly axis-parallel rays can conservatively keep the full cap interval when testing its outer cylinder.

In Torus Reef, **H** selects Banded, **Y** selects Annular, and **J** selects Quartic. Launch with `./build/dre_chamber --portal-experiment 56` and enter the portal.

## Reproduction

```sh
cmake -S . -B /tmp/dre-gfx020-candidate -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS=16
cmake --build /tmp/dre-gfx020-candidate -j 2
taskset -c 1 perf stat -x, -e cycles:u,instructions:u \
  -- /tmp/dre-gfx020-candidate/dre_geometry_lab_bench --reef-banded
```

The benchmark renders the five deterministic 320×180 Torus Reef routes. Each mode has five warmups and 24 timed frames, with three paired runs per route and reversed order in the middle pair. Timings include interval construction, marching, fallback and output writes. Camera setup, coverage and depth comparisons, checksums and presentation are outside the renderer timer.

The 352-byte primitive table and 460,800-byte color and depth payload are shared with the control. Each torus can contribute up to six local intervals, for a maximum of 384 bytes of range storage per ray versus 128 bytes for Annular. The candidate adds no heap scratch or persistent state.

## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled, and the `schedutil` governor. Aggregate counters recorded 252.99 billion user cycles and 215.76 billion user instructions across both modes, quartic renders, warmup and validation. [Raw paired results](results/ALT-019-M520.csv)

| Route | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | annular | 8.65–9.57 | 9.13–11.93 | 9.53–13.40 |
| Fixed | banded | 11.70–11.98 | 12.51–14.05 | 14.11–14.73 |
| Moving | annular | 8.78–9.82 | 10.53–11.55 | 11.17–13.31 |
| Moving | banded | 11.81–11.94 | 12.70–12.77 | 13.73–14.52 |
| Interior | annular | 44.26–44.50 | 51.43–52.86 | 55.28–60.07 |
| Interior | banded | 74.49–74.70 | 86.93–101.03 | 91.37–104.32 |
| Interior-Offset | annular | 45.40–45.78 | 49.21–54.06 | 52.81–54.85 |
| Interior-Offset | banded | 74.11–75.29 | 82.99–92.76 | 86.05–95.39 |
| Crossing | annular | 24.41–26.93 | 58.01–66.27 | 62.20–68.47 |
| Crossing | banded | 35.90–38.78 | 94.34–104.02 | 99.88–126.86 |

Banded removed 8.1% of march steps on the fixed and moving routes and 6.0% on the crossing route. It saved zero steps on either interior sweep. Median render time increased in every pair. Crossing p95 rose 57–69% and frames 9, 15 and 16 each took longer across the sampled passes. This implementation's additional clipping cost exceeded the benefit of the tighter bounds. Banded remains an opt-in comparison for the Work view.

Both modes matched Quartic coverage and coverage transitions on all sampled frames. Banded changed the approximate depth sequence on both exterior routes and on the crossing route. The crossing maximum shared-contact view-space Z error stayed at 0.00808 units, and the overall maximum was 0.00814 units. Crossing fallbacks fell from 14,306 to 14,289. Each mode's work counts and depth hashes repeated across runs. These results cover one scene, resolution and CPU. Color flicker and isolated clip-stage timing remain unmeasured.

## Validation

Release passed 50/50. Headless Debug and ASan/UBSan each passed 40/40. Leak detection was disabled. The first sanitizer run received SIGTERM after the geometry check passed. The rerun completed the full suite. The focused geometry check covers a grazing hit, a nearby miss, and an overlapping-tube interior exit. The X11 walkthrough entered the Torus Reef portal, selected Banded with **H**, and displayed its Work heat map with **Shift+F10**.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
```
