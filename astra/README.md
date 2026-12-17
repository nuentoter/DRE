# DRE Astra · Lantern Lane

![In-engine view of the night market](lantern.png)

Walk through a 96 m fictional market inspired by the density of Kowloon Walled City. Four streams of 192 pedestrians in total share a 4.26 m aisle. Look up past hanging signs, lanterns and cables to see laundry, compressors and covered bridges. All artwork is generated locally at startup.

## Run from the repository root

Use a C++20 compiler, CMake 3.20+, Ninja and SDL2 development files.

```sh
cmake -S astra -B build-astra -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-astra -j2
ctest --test-dir build-astra --output-on-failure
./build-astra/dre_astra
```

A normal top-level DRE build also includes the target at build/astra/dre_astra. The executable opens directly into the market, independently of the World Lab.

| Input | Action |
|---|---|
| WASD, Shift | Walk, hold to run |
| Mouse, left/right arrows | Look, turn |
| Tab | Toggle automatic walk |
| Space | Freeze or resume crowd |
| R | Reset camera |
| F | Toggle forced full scenery redraw |
| F12 | Write astra.ppm in the current directory, replacing any previous capture |
| Esc | Exit |

Start with the default 480×270 in a 960×540 software window on Ironlake. The title shows presented frame rate including pacing. Try --fullscreen for desktop scaling, --low for 320×180, --high for 640×360 or --native for 1366×768 internal sampling. The window size stays fixed unless fullscreen is requested. No OpenGL, Vulkan, llvmpipe override, AVX or asset download required.

## ASTRA-001 · Retaining a moving market

DRE's Chamber street builds box geometry. Its NPC implementation assembles people from body parts. The static backdrop experiments retain color, depth and draw order. This experiment specializes those ideas for a constrained street. Vertical planes use one perspective intersection per projected column. Static texels run vertically in memory while animated cutouts run horizontally. The floor samples a distorted reflection of static surfaces. A stable camera retains immutable scenery and depth. Each row restores only the span touched by the previous crowd pass. Back-to-front sprites test against static depth without changing it. Camera changes invalidate the whole backdrop. These techniques have precedent in billboard, column rendering and dirty-region engines. No novelty claim.

Hypothesis: retaining scenery lowers median fixed-view cost with identical frames. Fail on any pixel or static depth difference, stale camera reuse or median regression. A second comparison tests whether column storage lowers the walk median. The row layout and full redraw remain available as controls.

```sh
cmake -S astra -B headless -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=OFF
cmake --build headless
ctest --test-dir headless --output-on-failure
./headless/dre_astra --bench --rows
./headless/dre_astra --bench
./headless/dre_astra --bench --low
./headless/dre_astra --snapshot
```

Linux x86-64, AMD EPYC 9V74 virtual host, GCC 14.2, Release -O3 -DNDEBUG -ffp-contract=off. One thread. Hardcoded seeds, 30 warmups and 301 timed frames per case, simulated 30 Hz. Tour starts at t=0 for warmup, then covers t=1 through 11 seconds. Timings include crowd update and rasterization, exclude scene construction, camera scripting, full-frame checksums, scaling and presentation. Median and nearest-rank tails in ms. Hardware counters unavailable. Engine vector capacities total 5,959,536 bytes at 480×270, excluding allocator overhead, stack, startup scratch and SDL.

| Layout | Camera | Path | Median | p95 | p99 |
|---|---|---|---:|---:|---:|
| Rows | Fixed | Full | 0.970 | 1.694 | 4.432 |
| Rows | Fixed | Reuse | 0.151 | 0.283 | 0.441 |
| Rows | Tour | Full | 0.921 | 1.068 | 1.295 |
| Rows | Tour | Reuse | 0.925 | 1.079 | 1.203 |
| Columns | Fixed | Full | 0.776 | 1.340 | 3.729 |
| Columns | Fixed | Reuse | 0.154 | 0.277 | 0.394 |
| Columns | Tour | Full | 0.900 | 1.960 | 2.951 |
| Columns | Tour | Reuse | 0.865 | 1.045 | 1.130 |

All four paths agreed on checksums 7070420880590743603 (fixed) and 378749683680887862 (tour). The fixed-view median improved about 5× within the column layout. Tour frames all invalidate the cache. The small layout advantage needs repeat testing on target hardware, particularly given variable tails. At 320×180 the column reuse medians were 0.069 and 0.431 ms respectively.

For context, the existing CPU Reference at main 93a5b7e ran --room street --mode TC-007 --size 480x270 --frames 301 --warmup 30 in 1.076 / 1.336 / 1.569 ms on the same host (517 boxes, directly compiled with GCC -O3 -DNDEBUG -ffp-contract=off). Different content and geometry preclude a renderer ranking.

## Verification and limits

Release CTest passed headless and with SDL dummy video (SDL 2.26.5 headers and 2.32.4 runtime). Debug used the headless commands above with -DCMAKE_BUILD_TYPE=Debug and -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -no-pie". LeakSanitizer could not initialize under tracing. ASAN_OPTIONS=detect_leaks=0 ctest --test-dir debug passed with address and undefined behavior checks. The test compares 144 frames across 24 poses against the row-major full redraw, checks camera bounds and verifies crowd motion. Only the standalone Astra suite was run. Physical X11, Ironlake and the full parent test suite remain unverified.

The street has bounded walking, cylindrical billboard actors, lane motion and simple lateral avoidance. Actors may intersect or pop near the camera. The vertical look control shifts the horizon. Shops have no interiors, reflections omit pedestrians and bridges are scenery. The automatic tour loops back after 47 seconds. Changes to static panels or artwork require clearing Engine::valid before rendering.
