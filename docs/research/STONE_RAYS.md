# GFX-016 · Camera-ray reuse in stone resolve

The hypothesis is that reusing camera-ray terms across columns and rows reduces deferred stone resolve time while preserving every texture coordinate. The control is the default [covered-span renderer](RASTER_SPANS.md) with per-sample ray reconstruction. Both builds use full redraw with the same geometry, depth, lighting and procedural texture. Reusing loop-invariant arithmetic is an established optimization.

The candidate computes `forward + right * nx` once per active column and `up * ny` once per active row. It combines those values in the original order before multiplying by the recovered depth and adding the camera origin. The texture lookup, depth plane and winning material rules are shared. The column scratch array is stack-local, with a fixed 98,304-byte reservation at the maximum supported width and 15,360 bytes written at 640 pixels. There is no persistent payload increase. The candidate is selected at configuration time and affects the deferred material pass only.

`RasterProfile::material_ns` measures deferred resolve, including its setup and scan. `raster_ns` still includes resolve, so subtract the new field to get coverage and depth time in the covered-span control. This split leaves the existing regional benchmark columns comparable. Profiled draws include per-triangle clock reads. Use the uninstrumented benchmark for route latency.

## Reproduction

Run from the repository root. The control and candidate differ by `DRE_CHAMBER_STONE_RAYS`.

```sh
for kernel in OFF ON; do
  build=/tmp/dre-gfx016-release-$kernel
  cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF -DDRE_CHAMBER_STONE_RAYS="$kernel"
  cmake --build "$build" -j 3
done

out=/tmp/dre-gfx016-runs
mkdir -p "$out"
run() {
  name=$1 kernel=$2 tick=$3 frames=$4
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o "$out/$name.perf" -- \
    "/tmp/dre-gfx016-release-$kernel/dre_chamber_bench" --room labyrinth --mode TC-007 \
    --maze-size 16 --seed 12345 --size 640x480 --view shaded --tick "$tick" \
    --warmup 10 --frames "$frames" > "$out/$name.csv"
}
run full-control-1 OFF 0 1820
run full-candidate-1 ON 0 1820
run full-candidate-2 ON 0 1820
run full-control-2 OFF 0 1820
run gate-control OFF 65 60
run gate-candidate ON 65 60
run reveal-candidate ON 700 90
run reveal-control OFF 700 90
```

Render timing includes clearing, geometry, rasterization and material resolve. State sampling, checksums, allocation and SDL presentation are outside render timing. Reported median averages the two middle observations and p95 and p99 use nearest rank. Process user cycles and instructions include setup, warmup and checksums.

## Stage probe

This driver alternates profiled and unprofiled renders of each fixed route view. After two warmups of each kind, it reports the mean of ten samples per kind. Save it as `/tmp/dre-gfx016-probe.cpp` and compile it against either Release build.

```cpp
#include "dre/chamber/reference.hpp"
#include "worlds.hpp"

#include <array>
#include <chrono>
#include <iostream>

using namespace dre::chamber;
using Clock = std::chrono::steady_clock;

int main() {
    const MazeConfig maze;
    const auto scene = make_labyrinth(Scenario::dynamic,256,12345,maze);
    Reference renderer(640,480);
    for (std::uint64_t tick : {65u,720u,760u,1100u,1440u}) {
        const auto state = labyrinth_state(Scenario::dynamic,tick,maze);
        std::array<std::uint64_t,7> totals{};
        for (unsigned repeat = 0; repeat < 12; ++repeat) {
            RasterProfile profile;
            for (unsigned pass = 0; pass < 2; ++pass) {
                const bool timed_stages = pass == repeat%2;
                const auto begin = Clock::now();
                renderer.render(scene,state,Diagnostic::shaded,timed_stages ? &profile : nullptr);
                const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-begin).count();
                if (repeat >= 2) totals[timed_stages ? 5 : 6] += ns;
            }
            if (repeat < 2) continue;
            totals[0] += profile.clear_ns;
            totals[1] += profile.geometry_ns;
            totals[2] += profile.raster_ns-profile.material_ns;
            totals[3] += profile.material_ns;
            totals[4] += profile.diagnostic_ns;
        }
        std::cout << tick;
        for (auto total : totals) std::cout << ',' << total/1e7;
        std::cout << ',' << image_checksum(renderer.pixels()) << '\n';
    }
}
```

```sh
build=/tmp/dre-gfx016-release-OFF   # Repeat with ON
c++ -O3 -DNDEBUG -std=c++20 -ffp-contract=off -Iinclude -Isrc/chamber \
  /tmp/dre-gfx016-probe.cpp -L"$build" -ldre_chamber_reference \
  -ldre_chamber_scene -ldre_backdrop_kernel -o /tmp/dre-gfx016-probe
taskset -c 1 /tmp/dre-gfx016-probe
```

Probe columns are tick, clear, geometry, coverage/depth, material, diagnostic, profiled render, unprofiled render and color checksum. Times are in milliseconds.

| Tick | Coverage/depth control, ms | Coverage/depth candidate, ms | Material control, ms | Material candidate, ms | Unprofiled control, ms | Unprofiled candidate, ms |
|---|---:|---:|---:|---:|---:|---:|
| 65 | 21.39 | 11.29 | 15.15 | 5.69 | 41.35 | 21.71 |
| 720 | 8.79 | 10.33 | 13.18 | 9.41 | 25.62 | 22.73 |
| 760 | 5.74 | 7.06 | 9.55 | 6.52 | 18.23 | 16.66 |
| 1100 | 9.21 | 7.91 | 13.71 | 7.76 | 25.89 | 18.25 |
| 1440 | 5.94 | 5.85 | 12.61 | 8.62 | 20.49 | 16.68 |

Control material resolve took more time than coverage/depth in four of these five probes. The candidate spent less time in material resolve in all five. Profile stages summed to within 0.01 ms of externally timed profiled draws. The large coverage/depth difference at tick 65 shows the limits of this short diagnostic. Route timings and process counters below provide separate evidence.

## Route results

The reference machine is a Core i5 M 520 with 7.6 GiB RAM. Both binaries used GCC 16.2.1, C++20, `-O3 -DNDEBUG` and `-ffp-contract=off` for the renderer and scene. Runs used logical CPU 1 with turbo enabled and the `schedutil` governor. The two binaries were built in sequence in `/tmp/dre-span-release` and the control executable and reference library were copied out before enabling the experiment.

| Range | Kernel | Median, ms | p95, ms | p99, ms |
|---|---|---:|---:|---:|
| Full route, pair 1 | Control | 27.32 | 44.59 | 80.38 |
| Full route, pair 1 | Candidate | 23.85 | 47.80 | 76.31 |
| Full route, pair 2 | Candidate | 21.66 | 30.18 | 39.89 |
| Full route, pair 2 | Control | 25.79 | 34.34 | 40.83 |
| Gate | Control | 28.85 | 35.07 | 36.39 |
| Gate | Candidate | 23.36 | 27.58 | 30.48 |
| Reveal | Candidate | 20.10 | 26.89 | 30.99 |
| Reveal | Control | 23.95 | 31.50 | 40.84 |

Both full-route pairs matched the existing color and reciprocal-depth sequence checksums (`12602441519705390341` and `12877506019699006974`). The gate and reveal pairs also matched in both planes. All pairs matched in render work and persistent scene plus renderer payload (2,737,424 bytes). [Raw measurements](results/GFX-016-M520.csv)

Full-route median fell 12.7% and 16.0%. Candidate p95 rose 7.2% in the first pair and fell 12.1% in the reverse-order pair. Retired user instructions fell 6.45% in both pairs, and user cycles fell 16.4% and 18.4%. The difference between the two pairs' tail latencies limits confidence in the p95 effect. The candidate stays opt-in. Both full-route runs missed the 16.67 ms CPU render target. Interactive frame intervals remain unmeasured.

## Verification commands

```sh
ctest --test-dir /tmp/dre-span-release --output-on-failure
cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure
cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
  ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```

Nine control and candidate snapshots matched byte for byte at 319 × 241. For each binary use the benchmark workload above with `--size 319x241 --tick TICK --view VIEW --snapshot FILE` at ticks 65, 720 and 1440 in shaded, depth and wireframe views. Compare each pair with `cmp`.

Release passed 39/39, including the SDL software smoke tests with the dummy video driver. Debug headless and ASan/UBSan headless each passed 33/33. The sanitizer run had leak detection disabled. The Release build recovered from a truncated Ninja dependency log warning. Windowed presentation timing was outside this experiment.
