# LAB-003 Retain the lab across readout changes

The World Lab static prefix contains the room, destination preview, and fixed console geometry. The changing monitor text, selected detents, and readout values form a surface suffix. Automatic rendering restores the prefix and replays the suffix using the existing depth and draw-order rules. A desk change updates the full scene revision for frame reuse and layered lighting. A separate prefix revision preserves the backdrop. Camera, shading and prefix changes can still require a new backdrop.

The conventional control invalidates the whole backdrop on every readout change. The candidate retains the prefix and replays the changing geometry. This is standard retained-layer composition on the CPU. The main hypothesis is reduced fixed-view latency on edits. Replaying the suffix adds work on an unchanged frame, and a moving camera can fall back to a full redraw in either case.

The recorded measurements used the earlier two-desk layout. The deterministic fixture alternates between two monitor and desk states every four frames with the back wall open. It uses the same graphics geometry in both methods. Readout construction, warmup, color/depth checksums and SDL presentation are outside timing. The measured paths use shaded full-rate rendering, authored materials, and a default seed and starting tick. Use 64 measured frames and eight warmup frames. Run both methods at 640×480 and 1366×768 fixed, and at 640×480 with the scripted moving view. Reverse the case and method order for the second pass.

```sh
bench=/tmp/dre-menu-layers-release/dre_chamber_bench
"$bench" --room lab --size 640x480 --frames 64 --warmup 8 --lab-open --lab-retain --lab-readout
"$bench" --room lab --size 640x480 --frames 64 --warmup 8 --lab-open --lab-retain --lab-readout --lab-replay-readout
```

Use `--size 1366x768` for the native-size pair and `--lab-route` on the 640×480 pair for moving. CSV includes admitted builds and hits in the measured interval, retained payload, render-time percentiles, and sequence hashes. Hardware counters were not collected. The headless regression compares color and reciprocal depth for shaded, depth and wireframe views as readout content changes.

## Core i5 M 520 results

Intel Core i5 M 520 at 2.40 GHz with four logical processors and about 7.55 GiB RAM, Linux 7.2.14-arch1-1, GCC 16.2.1 Release. The renderer used `-O3 -DNDEBUG -ffp-contract=off`. Optional raster control, packed depth, stone-ray and row-profile switches were off. The ranges below are across two passes. At 64 frames, p99 is the maximum.

| Camera and size | Policy | Median ms | p95 ms | p99 ms | Payload MiB | Builds / hits |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Fixed 640×480 | Invalidate | 17.41–17.56 | 50.67–52.21 | 56.88–59.42 | 29.01 | 16 / 32 |
| Fixed 640×480 | Replay | 2.26–2.26 | 2.99–3.00 | 3.14–3.15 | 29.01 | 0 / 64 |
| Fixed 1366×768 | Invalidate | 30.06–31.20 | 116.45–122.42 | 124.60–127.24 | 57.31 | 16 / 32 |
| Fixed 1366×768 | Replay | 5.96–6.05 | 6.99–7.11 | 7.41–7.76 | 57.31 | 0 / 64 |
| Moving 640×480 | Invalidate | 18.67–20.07 | 33.35–33.60 | 35.13–35.14 | 24.32 | 0 / 0 |
| Moving 640×480 | Replay | 18.44–19.53 | 33.60–34.14 | 34.89–39.38 | 24.32 | 0 / 0 |

Color and reciprocal-depth sequence hashes matched in all pairs. After warmup, the fixed-view candidate registered 64 hits and zero builds. The control rebuilt 16 times. Fixed-view p95 fell in both resolutions. Moving-view timings overlapped, and that fixture never admitted a backdrop. These are CPU render timings for a readout edit every four frames. They do not characterize steady readouts or end-to-end interactive FPS. [Raw measurements](../results/LAB-003-M520.csv)

Release passed 44/44. Headless Debug and ASan/UBSan passed 37/37 each. Build configurations and CTest commands are recorded under [menu validation](RESEARCH_CATEGORIES.md#menu-validation). The sanitizer run disabled leak detection.
