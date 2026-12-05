# GFX-015 · Floor-cell depth queries

The hypothesis is that a single conservative depth query for a Labyrinth floor cell can save enough face and raster work to offset projecting its vertices and scanning its screen rectangle. The control is [GFX-014 box occlusion](BOX_OCCLUSION.md). The candidate retains the same box queries and also queries each consecutive group of eight floor triangles. Labyrinth generation emits four two-triangle panels per cell. The query uses the actual group vertices, including those in a final partial group, and preserves submission order. Depth-buffer occlusion has established prior art. [Greene, Kass and Miller, 1993](https://www.cs.princeton.edu/courses/archive/spr01/cs598b/papers/greene93.pdf)

The query runs after box draws. It uses the control's rounded projection, reciprocal-depth ceiling and 4,096-sample scan cap. A group whose vertices require clipping, whose bounds exceed the cap, or whose rectangle has any sample that fails the depth bound goes through ordinary face submission. The candidate uses the existing depth plane and requires no stored cell bounds. It groups floor triangles only. Labyrinth boxes keep their individual queries.

## Reproduction

```sh
cmake -S . -B /tmp/dre-span-release -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF
cmake --build /tmp/dre-span-release -j 3
ctest --test-dir /tmp/dre-span-release --output-on-failure

out=/tmp/dre-gfx015-runs
mkdir -p "$out"
run() {
  name=$1
  tick=$2
  frames=$3
  shift 3
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o "$out/$name.perf" -- \
    /tmp/dre-span-release/dre_chamber_bench --room labyrinth --mode TC-007 \
    --maze-size 16 --seed 12345 --size 640x480 --view shaded \
    --tick "$tick" --warmup 10 --frames "$frames" "$@" > "$out/$name.csv"
}
run box-1 0 1820 --box-occlusion
run cell-1 0 1820 --cell-occlusion
run cell-2 0 1820 --cell-occlusion
run box-2 0 1820 --box-occlusion
run gate-box 65 60 --box-occlusion
run gate-cell 65 60 --cell-occlusion
run reveal-cell 700 90 --cell-occlusion
run reveal-box 700 90 --box-occlusion
```

The full route includes the approach, gate crossing, turns and chamber reveal. Each run warms up ten frames. Render time includes clearing, queries, geometry, rasterization and material resolve. State sampling, setup, checksums and SDL presentation are outside render timing. The median averages the middle observations and p95 and p99 use nearest rank. Process user cycles and instructions include setup, warmup, render and checksums.

Both paths used the same GCC 16.2.1 Release binary compiled as C++20 with `-O3 -DNDEBUG` and `-ffp-contract=off` for the scene and renderer. The reference machine is a Core i5 M 520 with two cores, four logical CPUs and 7.6 GiB RAM. Runs used logical CPU 1 with turbo enabled and the `schedutil` governor.

## Results

| Range | Kernel | Median, ms | p95, ms | p99, ms |
|---|---|---:|---:|---:|
| Full route, run 1 | Box | 23.71 | 32.57 | 41.40 |
| Full route, run 1 | Box and floor cell | 21.10 | 28.96 | 35.98 |
| Full route, run 2 | Box | 21.42 | 28.65 | 38.69 |
| Full route, run 2 | Box and floor cell | 21.72 | 30.84 | 37.75 |
| Gate | Box | 21.39 | 26.00 | 27.28 |
| Gate | Box and floor cell | 21.65 | 24.51 | 29.94 |
| Reveal | Box | 21.12 | 26.20 | 35.25 |
| Reveal | Box and floor cell | 19.95 | 25.19 | 28.74 |

On both full runs, the candidate rejected 698,000 floor triangles, reducing rasterized triangles by 27.87% and covered samples by 1.02%. Its 95,805 admitted cell queries read 35,899,240 depth samples. Every control/candidate pair matched in color checksum, reciprocal-depth checksum, box work, depth writes and scene plus renderer payload (2,737,424 bytes). The full-route checksums were `12602441519705390341` for color and `12877506019699006974` for depth. [Raw measurements](results/GFX-015-M520.csv)

Full-route p95 fell 11.1% in the first pair and rose 7.7% in the second. Retired user instructions fell 1.92% in both, while user cycles fell 8.15% in the first pair and rose 1.83% in the second. The single gate and reveal comparisons reduced user cycles by 1.49% and 4.43%, respectively. Gate p99 rose. This establishes a reduction in submitted work with mixed latency. The candidate remains opt-in, and the 16.67 ms target remains open. Interactive frame intervals remain unmeasured.

## Direction

At five fixed route states, rasterization and stone resolve accounted for 86–91% of the instrumented render time. The probes used the cell candidate in shaded mode at ticks 65, 720, 760, 1100 and 1440. For each state, the first two renders warmed the kernel and the next ten were averaged using `RasterProfile`. Per-triangle timers add overhead to this diagnostic. The probes guide the next experiment and the full-route pairs remain the latency comparison.

1. **Measure the two pixel costs separately.** Split the raster profile into depth/coverage work and final material resolve. Compare the gate and reveal and verify stage totals against uninstrumented render times. Even the faster cell run needs about 42% lower p95 to reach 16.67 ms.
2. **Optimize the dominant pixel stage at identical output.** If final material resolve dominates, test reuse of the per-column and per-row screen coordinates while retaining the current floating-point expression order and texture samples. If interpolation dominates, compare a packed depth kernel with the scalar reference. Retain the scalar fallback and verify both output planes across the full route.
3. **Keep geometry rejection as an opt-in experiment.** GFX-013 removed about 20% of covered samples and slowed both pairs. GFX-014 and GFX-015 removed many triangles, with smaller changes in covered samples and variable latency. A further occlusion candidate should demonstrate fewer expensive pixel operations and lower total phase time, including query maintenance. Interleave matched route segments in both orders and keep a full-route acceptance run. Measure simulation and SDL presentation once the CPU budget is met.

Reproduce the stage probes with this small driver and the same Release libraries.

```sh
cat > /tmp/dre-gfx015-profile.cpp <<'CPP'
#include "dre/chamber/reference.hpp"
#include "worlds.hpp"
#include <array>
#include <iostream>

using namespace dre::chamber;

int main() {
    const MazeConfig maze;
    const auto scene = make_labyrinth(Scenario::dynamic,256,12345,maze);
    Reference renderer(640,480,OcclusionPolicy::cell_depth);
    for (std::uint64_t tick : {65u,720u,760u,1100u,1440u}) {
        std::array<std::uint64_t,4> totals{};
        for (unsigned repeat = 0; repeat < 12; ++repeat) {
            RasterProfile profile;
            renderer.render(scene,labyrinth_state(Scenario::dynamic,tick,maze),
                            Diagnostic::shaded,&profile);
            if (repeat < 2) continue;
            totals[0] += profile.clear_ns;
            totals[1] += profile.geometry_ns;
            totals[2] += profile.raster_ns;
            totals[3] += profile.diagnostic_ns;
        }
        std::cout << tick;
        for (auto total : totals) std::cout << ',' << total/1e7;
        std::cout << '\n';
    }
}
CPP
c++ -O3 -DNDEBUG -std=c++20 -ffp-contract=off -Iinclude -Isrc/chamber \
  /tmp/dre-gfx015-profile.cpp -L/tmp/dre-span-release -ldre_chamber_reference \
  -ldre_chamber_scene -ldre_backdrop_kernel -o /tmp/dre-gfx015-profile
taskset -c 1 /tmp/dre-gfx015-profile
```

## Verification

```sh
cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure

cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```

The focused chamber test compares both full output planes for a covered group and a final one-triangle group. It rechecks visibility after editing one triangle and after removing the occluder. The face submission count must equal the control count minus the rejected triangles.

The two paths produced nine byte-identical PPMs at 319 × 241 at ticks 65, 720 and 1440 in shaded, depth and wireframe views. Use the same Labyrinth scenario and seed as the timed run with `--size 319x241 --tick TICK --view VIEW --snapshot FILE` and compare with `cmp`.

Release passed 39/39, including SDL software smoke tests. Debug headless and ASan/UBSan headless each passed 33/33. The sanitizer run used leak detection disabled. Ninja recovered from truncated dependency log warnings on reopening the Release build.
