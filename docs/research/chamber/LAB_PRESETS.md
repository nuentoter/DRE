# LAB-004 World Lab graphics presets

The right-hand **Top 5 Presets** console offers five profiles ordered from native detail to maximum throughput. Aim at a row’s **SET** button and click. An amber lamp indicates that the current profile settings match. Editing a covered setting clears the match. Presets apply the listed pipeline, scale and relief, plus shaded view, full shading, authored textures, shine off and exact frame reuse on. NPCs, NPC detail, destination mesh, simulation tick and destination selection remain independent.

## Hypothesis and comparison

The most useful settings combinations depend on where the CPU spends time. Screen-space row bands avoid the extra layer buffers and merge. Layered rendering divides geometry submission, which may help when relief remains dense at lower pixel counts. Both techniques are established. The control is serial, full-rate authored shading at native resolution and high relief. The candidate matrix crosses three render scales, three relief levels and three moving pipelines. Separate probes change shading rate, texture and shine one at a time. A fixed-camera pair compares the serial control with backdrop retention while sparks still animate.

The CPU-only fixture uses seed 12345, the open lab wall and 30 frames spaced 12 ticks apart around the six-second route. Each process warms up with eight frames. The repeat reverses the row-band and layered sweep and repeats the native serial and fixed controls. The timings exclude fixture construction, SDL, output scaling, checksums and I/O. Payload includes the scene, renderer and any retained backdrop buffers. It excludes OS allocations and thread stacks. The route includes the physical preset console and uses the benchmark’s open-wall fixture with a destination label. Live NPCs, appended destination geometry, exact-frame skipping and presentation are outside this comparison. Hardware counters were not collected.

## Reproduce

Run from the repository root on an idle machine. Build Release with Ninja and leave the optional packed depth, stone rays, row profiling and raster control switches off.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build -j2
bench=./build/dre_chamber_bench

moving() {
    size=$1 relief=$2
    shift 2
    "$bench" --room lab --lab-open --lab-route --lab-stride 12 \
        --frames 30 --warmup 8 --size "$size" --lab-relief "$relief" "$@"
}
for size in 1366x768 1025x576 683x384; do
    for relief in 10 6 3; do
        moving "$size" "$relief"
        moving "$size" "$relief" --row-bands
        moving "$size" "$relief" --lab-layered
    done
done
for rate in 1 2; do moving 1025x576 6 --lab-rate "$rate"; done
for texture in 1 2; do moving 1025x576 6 --lab-layered --lab-texture "$texture"; done
for shine in 1 2 3 4 5 6; do moving 1025x576 6 --lab-layered --lab-shine "$shine"; done

"$bench" --room lab --lab-open --frames 30 --warmup 8 --size 1366x768
"$bench" --room lab --lab-open --frames 30 --warmup 8 --size 1366x768 --lab-retain
```

Repeat the parallel matrix from 683×384 to 1366×768 with relief 3, 6, 10 and layers before bands, followed by the native moving serial control and the fixed pair. The three sizes match the live panel’s rounded-up scale at a 1366×768 window. With 30 samples, p99 is the maximum; the result can move with brief scheduling delays.

## Core i5 M 520 results

Intel Core i5 M 520 at 2.40 GHz, four logical processors, 7.55 GiB RAM, Linux 7.2.14-arch1-1, GCC 16.2.1. Release used `-O3 -DNDEBUG` and the renderer used `-ffp-contract=off`.

| Profile | Settings | Camera | Median ms | p95 ms | p99 ms | Payload MiB |
| --- | --- | --- | ---: | ---: | ---: | ---: |
| Native Detail | 100%, Auto, high relief | fixed | 4.69–4.86 | 5.29–6.04 | 5.37–6.12 | 40.97 |
| Native Motion | 100%, row bands, medium relief | moving | 23.27–27.08 | 33.25–34.57 | 34.64–38.48 | 16.69 |
| Balanced | 75%, row bands, medium relief | moving | 15.64–17.80 | 24.68–29.07 | 28.18–29.23 | 13.19 |
| Scene Detail | 50%, layered, high relief | moving | 11.71–13.50 | 17.21–18.14 | 18.86–19.07 | 23.30 |
| Max FPS | 50%, row bands, low relief | moving | 7.52–8.30 | 10.93–13.28 | 11.85–15.32 | 10.61 |
| Native serial control | 100%, serial, high relief | moving | 40.02–50.17 | 60.83–74.01 | 68.75–79.38 | 24.96 |
| Fixed serial control | 100%, serial, high relief | fixed | 53.58–54.04 | 60.36–63.03 | 65.65–69.05 | 24.96 |

Native Detail uses Auto. The fixed row measures retained backdrop rendering. A moving camera in the lab takes Auto’s layered fallback. The corresponding moving native/high layered median was 32.32–33.26 ms. Exact-frame reuse is enabled for all five profiles, so a held view and held tick can skip rendering altogether when the full frame key matches. The benchmark measures actual render calls.

The pipeline controls matched color and reciprocal-depth checksums at every equal scale and relief combination. The fixed retained and serial controls also matched. The material and shading probes preserved reciprocal depth. Render scale and relief intentionally change the image. This sweep measured renderer time and did not score perceptual quality.

- **Pixel work.** At medium relief with row bands, dropping from native to 75% saved roughly 33–34% of paired median render time. Balanced keeps more edge detail than either half-resolution profile.
- **Geometry.** At native scale with row bands, medium relief reduced the median by 18–23% versus high relief. Low relief ran faster again. At half resolution with high relief, layers beat bands in both passes. Scene Detail uses that combination to keep the fine surface geometry while reducing pixel work.
- **Pipeline and memory.** At 75% with medium relief, bands had the lower median and used 13.19 MiB versus 22.20 MiB for layers. Layers had the lower p95 in both passes. At 50% with low relief, bands had the lowest moving median in both passes. Run-to-run variation is visible in the tails.
- **Shading and materials.** Adaptive and coarse shading route to serial and did not beat the default full-rate parallel profiles here. Flat texture was faster in the isolated 75% layered probe and visibly simplifies materials. The shine probes were single runs, with similar medians and variable tails. All five profiles keep authored textures and full shading, with shine off. The switches remain available for comparison.

These results characterize this World Lab route on one machine. Test individual destinations and real movement at your preferred window size before generalizing the rankings. Use the game’s presented FPS and CPU render-time readouts together. [Raw sweep and reverse-pass measurements](../results/LAB-004-M520.csv)

## Validation

Release with SDL passed 44 tests. Headless Debug and headless ASan/UBSan each passed 37. LeakSanitizer reported that it could not run under the sandbox, so the successful ASan/UBSan run used `ASAN_OPTIONS=detect_leaks=0`. In an X11 software window, all five **SET** buttons lit their corresponding amber lamp. Automated headless coverage checks every button’s hit area and verifies preset values against the existing graphics controls.

```sh
ctest --test-dir /tmp/dre-menu-layers-release --output-on-failure
ctest --test-dir /tmp/dre-menu-layers-debug --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
    ctest --test-dir /tmp/dre-menu-layers-san --output-on-failure
```
