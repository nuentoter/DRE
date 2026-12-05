# ALT-018 · Admit Annular by camera occupancy

The hypothesis is that switching to Polynomial inside the reef recovers the time spent building annular bounds on interior frames while keeping Annular's pruning on exterior frames. The control uses Annular everywhere. The candidate reuses ALT-014's frame-level occupancy predicate, evaluating the implicit torus equation at the camera for up to four tori before ray dispatch. A non-positive result on any torus selects Polynomial. All other frames use Annular, including views from inside the scene's bounding sphere and outside the tubes. This combines established implicit solid membership and the existing dispatch with ALT-017's bounds. The quartic solver provides the numerical coverage and first-hit depth reference. [Interval admission](REEF_INTERVAL_ADMISSION.md) · [Annular traversal](REEF_ANNULAR.md)

In the World Lab, enter Torus Reef via portal experiment 56 and press **P** for Auto Annular, **Y** for always-on Annular, or **J** for Quartic. Press **F10** to cycle diagnostics. The HUD shows whether automatic traversal is using Annular or Polynomial.

## Reproduction

```sh
cmake -S . -B /tmp/dre-gfx020-candidate -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  -DDRE_CHAMBER_INCREMENTAL_SPANS=ON -DDRE_CHAMBER_INCREMENTAL_MIN_ROWS=16
cmake --build /tmp/dre-gfx020-candidate -j 2
taskset -c 1 perf stat -x, -e cycles:u,instructions:u \
  -- /tmp/dre-gfx020-candidate/dre_geometry_lab_bench --reef-auto-annular
```

The capture uses 320×180 and the same fixed, moving, interior, offset interior and crossing routes as ALT-017. Each variant renders five warmups and 24 timed frames per route, repeated in three pairs with reversed order in the middle pair. The timer includes occupancy, traversal, fallback and output writes. Camera sampling, quartic comparison, checksums and display are outside the candidate timing. The CSV records the number of frames that used Annular, evaluation counts, coverage, changes in coverage, first-hit view-space Z error and depth hashes.

The candidate uses the same 352-byte primitive table and 460,800-byte color and depth payload as the control. Each ray uses at most eight local intervals when Annular is active. The frame selection adds no heap allocation or persistent state.

## Results on the Core i5 M 520

GCC 16.2.1 compiled C++20 Release with `-O3 -DNDEBUG -ffp-contract=off`. The capture used logical CPU 1, Linux 7.2.14-arch1-1, 7.55 GiB RAM, turbo enabled and the `schedutil` governor. Aggregate counters recorded 220.08 billion user cycles and 185.76 billion user instructions across both modes, quartic renders, warmup and validation. The initial capture received SIGTERM. The table and CSV use the complete rerun. [Raw paired results](results/ALT-018-M520.csv)

| Route | Traversal | Median ms | p95 ms | p99 ms |
|---|---|---:|---:|---:|
| Fixed | annular | 8.42–9.68 | 9.36–12.18 | 9.63–12.26 |
| Fixed | auto-annular | 8.42–8.52 | 9.26–10.84 | 9.31–11.66 |
| Moving | annular | 8.64–8.70 | 9.23–12.06 | 10.39–13.53 |
| Moving | auto-annular | 8.48–8.53 | 9.10–9.54 | 9.41–10.86 |
| Interior | annular | 40.82–41.57 | 48.21–50.39 | 48.47–52.44 |
| Interior | auto-annular | 24.52–25.08 | 26.15–32.41 | 26.43–36.16 |
| Interior-Offset | annular | 41.85–42.61 | 44.81–64.16 | 48.52–65.19 |
| Interior-Offset | auto-annular | 25.63–26.76 | 29.23–37.53 | 32.11–38.00 |
| Crossing | annular | 23.18–25.75 | 54.13–57.80 | 57.82–59.16 |
| Crossing | auto-annular | 22.53–23.91 | 55.90–58.49 | 58.52–62.77 |

Auto Annular lowered median time by 37.0–41.0% across the six paired interior sweeps. It ran Polynomial on all interior frames and Annular on all exterior frames. On the crossing route it ran Annular on 21 of 24 frames. Crossing median and p95 varied by pair. The slow frames at indices 9, 15 and 16 still used Annular. Across all five routes the depth sequence hashes, march work and fallback counts matched always-on Annular.

Both modes matched quartic coverage and coverage transitions on all sampled frames. The largest shared-contact view-space Z error was about 0.00810 units. The result supports occupancy selection for reducing interior cost. Crossing p95 remained above 55 ms in Auto Annular. The fixture covers one layout, resolution and CPU, and leaves color flicker unmeasured.

## Remaining crossing cost

Camera occupancy does not distinguish among the expensive exterior rays on frames 9, 15 and 16. A directional stepping experiment could bound how fast each torus distance can decrease along a candidate ray segment. A certified bound for every relevant torus would establish how far the segment stays outside the union. The test should charge bound evaluation to the traversal, retain the current conservative step near grazing contacts, and check depth and coverage against Quartic. [Segment Tracing Using Local Lipschitz Bounds](https://doi.org/10.1111/cgf.13951)

## Validation

Release passed 50/50. Headless Debug and ASan/UBSan each passed 40/40, with leak detection disabled. Focused checks compare automatic and explicitly selected kernels for Work pixels, depth and work counters at spawn, inside a tube and in a torus hole. The SDL dummy smoke test launched the staged portal. An X11 walkthrough entered Torus Reef, switched from **Y** to **P**, and displayed the Work diagnostic with **Shift+F10**.

```sh
ctest --test-dir /tmp/dre-gfx020-candidate --output-on-failure -j 1
ctest --test-dir /tmp/dre-gfx020-debug --output-on-failure -j 1
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=halt_on_error=1 \
  ctest --test-dir /tmp/dre-gfx020-san --output-on-failure -j 1
SDL_VIDEODRIVER=dummy /tmp/dre-gfx020-candidate/dre_chamber \
  --portal-experiment 56 --size 640x360 --smoke
```
