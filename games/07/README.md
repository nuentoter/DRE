# For the Love of the Wheel · Phase 01

[Design, milestone map and session log](../07-for-the-love-of-the-wheel.md)

![Hatchback approaching the first cone gate](cone-run.png)

From the DRE root on this working branch, build the standalone target with the local `astra/art.hpp` and `astra/solids.hpp` headers available.

```sh
cmake -S games/07 -B build/wheel -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/wheel
ctest --test-dir build/wheel --output-on-failure
./build/wheel/dre_wheel
```

**P** plays the reference drive. **W** accelerates, **A/D** steer, **S** brakes, **R** resets and **Esc** quits. Line up with each pair of cones in order. Release the throttle after reaching about 43 km/h. Start braking several metres before the checkered line and stop in the green zone. The top left shows gate progress and speed. A red strip marks failure and green marks success. The car cannot reverse in this fixture.

## Simulation contract

- `lane.hpp` owns the input tape, fixed clock and rules. Positive X points right and positive Z runs down the lane. Heading starts at zero radians. At 120 Hz update speed first, integrate heading using a bicycle model, then advance along the new heading. Throttle adds 4 m/s², coasting removes 0.25 m/s² and braking takes priority at 6 m/s². Speed is limited to 0–18 m/s. Steering uses ±0.32 radians with a 2.45 m wheelbase.
- The footprint is 3.8 × 1.7 m. Cone contact uses an oriented rectangle with a 0.17 m margin. The lane spans X ±7 m. Four 4 m openings alternate right and left. The car centre must stop at Z 62–70 m. The road edges and missed gates end the attempt. Trees and guardrails are scenery.
- The tape accelerates for 360 ticks, then coasts through eight 40-tick steering samples. Braking starts at tick 760. Tick 1080 resets the whole car. Pacing tests feed the same tape independently of rendering. Live input is sampled once per displayed frame with a 100 ms catch-up cap.
- `view.hpp` draws a 480×270 follow view using Astra's CPU box rasterizer. `main.cpp` owns display, verification, snapshots and frame sampling. Keep the game build separate from the chamber benchmarks. The local Astra headers are required even in headless mode.

## Reproduce the checks

```sh
build/wheel/dre_wheel --test
(cd build/wheel && ./dre_wheel --snapshot)
for run in 1 2 3; do /usr/bin/time -f '%M KiB' build/wheel/dre_wheel --frames; done
cmake -S games/07 -B /tmp/wheel-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -no-pie"
cmake --build /tmp/wheel-debug
env -u LD_PRELOAD UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir /tmp/wheel-debug --output-on-failure
```

## WHEEL-001 · Replay and render baseline · 2026-12-18

Hypothesis — Tick-indexed inputs produce the same state under different frame schedules. Fixed stepping and the bicycle model are conventional controls. No novelty or comparative speed claim.

The control steps the tape directly. The candidate accumulates synthetic frame durations for 30, 60 and 144 Hz. All 1,200 tick states per schedule matched exactly in the same build, including position, speed, heading, gates and result. The independent stopping target allows 1 mm per coordinate and 1e-8 rad of heading error.

| Completed ticks | X m | Z m | Speed m/s | Gates |
|---|---:|---:|---:|---:|
| 360 | 0 | 18.0500 | 12 | 0 |
| 440 | 2.09754 | 25.6130 | 11.8333 | 1 |
| 680 | 0.16735 | 47.7419 | 11.3333 | 4 |
| 1000 | 0.16735 | 65.5859 | 0 | 4 |
| 1081 | 0 | 0 | 0 | 0 |

Straight-line bypass failed as intended. A repeated stopped view matched pixel for pixel after drawing a moving view. SDL dummy-driver presentation passed. The sandbox initially prevented LeakSanitizer from inspecting threads under ptrace. The identical headless CTest passed outside the sandbox with address, leak and undefined-behavior checks enabled.

Intel Core i5 M 520 at 2.40 GHz, Linux x86-64, GCC 16.2.1, C++20, Release `-O3 -DNDEBUG -ffp-contract=off`. Each process rendered two ticks per image, 50 warmup images and 500 timed images. Median uses the middle pair and percentiles use nearest rank. Physics, checksum, setup and SDL presentation are outside the render timer. Peak RSS covers the process.

| Run | Median ms | p95 ms | p99 ms | Peak KiB |
|---|---:|---:|---:|---:|
| 1 | 2.173 | 2.643 | 3.128 | 6196 |
| 2 | 2.180 | 2.566 | 2.862 | 6176 |
| 3 | 2.180 | 2.738 | 2.993 | 6228 |

All three frame checksums were 24609255. Hardware counters unavailable. The result supports schedule independence for this fixture only. Physical display refresh, live keyboard feel, other CPUs and full county workloads remain untested.
