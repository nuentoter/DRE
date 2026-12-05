# LAB-002 World Lab graphics and pipeline comparisons

Use the physical graphics desk on the right of the entry aisle, or open **Lab Graphics** with **E** near the portal console. Both cover NPCs and their detail, destination mesh density, shading rate, texture, shine, simulation hold, diagnostics, and the four performance controls below. The desk exposes direct switches and stepped sliders. The full-screen panel supports mouse and keyboard navigation. **Tab** opens Destination for the portal and research choices.

| Key | Control | Comparison and limits |
| --- | --- | --- |
| P | Render pipeline | Auto admits static backdrop reuse and uses the existing layered fallback in World Lab. Serial forces full redraw. Layered distributes scene ranges across workers and merges their buffers. Parallel Row Bands repeat geometry submission but write disjoint rows directly into the final color and depth planes. Both parallel methods fall back to serial when the required worker or shading conditions are unavailable. |
| U | Render scale | 100%, 75%, and 50% render inside the same output window. At 1366×768, the two lower settings render 1025×576 and 683×384, respectively. Lower scales trade fine detail and edge quality for less pixel work. HUD text stays at window resolution. |
| K | Lab stone relief | Switch the floor and wall relief grids between 10×10, 6×6 and 3×3 quads per stone patch. Lower settings preserve the material and collision geometry while simplifying decorative surface shape. |
| Y | Exact frame reuse | Skip NPC emission and rendering when camera and scene state, scene revision, actor pose, display mode, and graphics settings match the previous render. Still blit and update the HUD. Use F8 to hold animated rooms. Movement and settings changes cause a fresh render. |

The pipeline, scale and reuse choices carry between rooms during the session. Scene and material controls apply in the lab and carry their edited values into the portal destination. The Destination page can override those launch settings. The full-rate shaded row-band path needs at least three reported logical processors and three output rows. It uses the same camera transform, per-pixel face order and material math as serial. A reduced scale changes the sampled image and should be judged during movement as well as on a held frame.

## Hypothesis and method

Screen-space partitioning and persistent frame reuse are established techniques. The row-band hypothesis was that shading and raster work in parallel could outweigh repeated geometry by avoiding the layer merge and four extra full-frame color/depth planes. Scene and camera inputs were deterministic. The comparison used the open-gate LAB-001 path with animated sparks, plus a separate fixed-camera serial/backdrop pair. Each case used eight warmup frames and 48 measured frames, repeated in reverse order. Timing surrounded the CPU renderer and excluded scene setup, warmup, validation and SDL. Memory reports the scene and renderer payload and excludes OS and worker stack costs. Separate process counters include warmup, scene setup and checksum work.

```sh
bench=/tmp/dre-menu-layers-release/dre_chamber_bench
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-retain
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-route --lab-open
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-route --lab-open --lab-layered
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-route --lab-open --row-bands
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-route --lab-open --lab-layered --lab-relief 6
"$bench" --room lab --size 1366x768 --frames 48 --warmup 8 --lab-route --lab-open --lab-layered --lab-relief 3
"$bench" --room lab --size 1025x576 --frames 48 --warmup 8 --lab-route --lab-open --lab-layered
"$bench" --room lab --size 683x384 --frames 48 --warmup 8 --lab-route --lab-open --lab-layered
```

## Core i5 M 520 results

Intel Core i5 M 520 at 2.40 GHz, four logical processors and about 7.55 GiB RAM, Linux 7.2.14-arch1-1, GCC 16.2.1. Release used `-O3 -DNDEBUG` and `-ffp-contract=off` for the renderer. Packed depth, optional stone-ray mode, row profiling and the raster control switches were off. Seed 12345, authored texture, full-rate shading, starting tick 0. A preliminary run overlapped validation and was discarded. The 48-frame moving capture covers the start of the route, including the approach to the console. With 48 frames, p99 selects the maximum.

| Workload | Median ms | p95 ms | p99 ms | Payload MiB | Source triangles |
| --- | ---: | ---: | ---: | ---: | ---: |
| Fixed serial | 53.43–64.12 | 62.89–71.17 | 66.37–74.40 | 16.53 | 92,400 |
| Fixed retained | 4.32–4.45 | 5.08–5.39 | 5.35–5.71 | 32.54 | 92,400 |
| Moving serial | 49.95–59.77 | 59.26–65.59 | 63.07–74.75 | 16.53 | 92,690 |
| Moving layered | 34.28–39.41 | 40.18–43.90 | 45.42–46.43 | 32.86 | 92,690 |
| Moving row bands | 38.90–43.80 | 44.53–51.23 | 46.37–56.32 | 16.85 | 92,690 |
| Moving layered, medium relief | 31.64–34.15 | 33.86–38.18 | 37.59–41.19 | 32.68 | 45,074 |
| Moving layered, low relief | 29.95–31.04 | 35.95–37.11 | 37.78–39.08 | 32.60 | 24,986 |
| Moving layered, 75% scale | 23.13–26.15 | 28.50–31.91 | 30.81–35.28 | 22.36 | 92,690 |
| Moving layered, 50% scale | 15.09–16.61 | 18.42–18.54 | 21.44–23.77 | 14.85 | 92,690 |

The fixed retained and serial passes matched color and reciprocal-depth checksums in each pair. The three native moving pipelines also matched both checksums. Row bands reduced native moving median time by 22–27% against serial and used 16.85 MiB versus 32.86 MiB for layered. Layered was faster in both timing pairs. Repeated geometry and uneven screen coverage can limit row-band scaling. Auto retains the existing default. These timings measure the headless benchmark fixture without the interactive graphics desk.

Medium relief reduced source triangles from 92,690 to 45,074 and reduced paired layered medians by about 8–13% at native resolution. The low setting cut source triangles to 24,986. At ticks 0, 47 and 137, full-image mean absolute RGB error versus high relief was 0.33–1.01 levels per channel for medium and 0.39–1.27 for low, on the 0–255 scale. These three captures do not characterize close-up or motion quality over the entire route. The 50% scale cut the paired layered medians by 56–58% while changing pixel-level detail. The native-scale results compare exact work only where checksums agree. [Raw measurements](../results/LAB-002-M520.csv)

A separate `perf stat -e cycles,instructions` per pipeline on the same 48-frame moving fixture recorded 14.78 billion user cycles and 15.94 billion instructions for bands, and 12.46 billion cycles and 11.25 billion instructions for layers. These counts include all worker threads and untimed benchmark work.

The 640×480 X11 walkthrough opened Graphics, switched to Destination, and returned to the lab with the tick held. The scene crop matched across serial, exact reuse and row bands. Changing scale and stone relief produced fresh, distinct images. Release passed 42/42, and headless Debug and ASan/UBSan each passed 35/35 using the [menu validation configurations](RESEARCH_CATEGORIES.md#menu-validation). Leak detection was disabled in the sanitizer run.
