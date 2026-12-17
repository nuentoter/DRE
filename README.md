# Differential Reality Engine

DRE is a CPU-native graphics research platform. Compute what changes. Preserve what remains. Genesis provides a diagnostic framebuffer, and the computational microscope measures small paired experiments before they inform graphics architecture.

## [DRE Astra · Lantern Lane](astra/README.md)

Explore a crowded vertical market with 192 moving pedestrians and a CPU-only renderer. [Build, controls and measurements](astra/README.md)

![Lantern Lane](astra/lantern.png)

## Build and verify

Requirements are a C++20 compiler (GCC or Clang), CMake, Ninja, and Linux x86-64. The software display uses SDL2.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
./build/dre_bench
./build/dre_lab
```

Configure a separate build with `-DDRE_DISPLAY=OFF` to build without SDL2. Use `SDL_VIDEODRIVER=dummy ./build/dre_lab --smoke` to exercise a single software update without a window server.

## Run the experiments

```sh
./build/dre_microscope --iterations 101 --warmup 10 --seed 12345 > microscope.csv
./build/dre_gen003 --iterations 101 --warmup 10 --size 2097152 > memory.csv
```

`dre_gen001` through `dre_gen008` run independently. The suite supports `--experiment 1..8` and all drivers accept `--help`. See the [experiment specification](docs/research/MICROSCOPE.md) and [reference-machine results](docs/research/results/GENESIS-M520.md).

## DRE World Laboratory

```sh
./build/dre_chamber --size 640x480
./build/dre_chamber_bench --room labyrinth --mode TC-007 --size 320x240 --frames 101
```

Choose a room with **0–9** or click its row, then select **Play**. You can choose a scenario where available and add a microscope experiment from the research tabs. **F2–F8** set the same live options in the menu and in a room. Move with **WASD** and look with the mouse. **Tab** toggles scripted travel, **O** operates the Labyrinth gate, **F1** toggles collision, and **Esc** returns to the menu. The existing Throne Room v1, Crowded Street and Applelight Forest also appear in the menu. The headless benchmark works with `-DDRE_DISPLAY=OFF`. See the [World Laboratory guide](docs/research/chamber/WORLD_LAB.md) for configuration and benchmarking.

The World Lab's far wall previews the selected experiment. Choose **Sphere Orchard**, **Torus Reef**, **Polynomial Nebula**, or **Apollonius Vault** under **Scene** and walk through the wall to enter its CPU renderer. `./build/dre_chamber --portal-experiment 58` stages Apollonius Vault directly. **F10** cycles views, **1–4** switches engines after crossing, and **Esc** returns to the hub. [Alternative geometry and controls](docs/research/ALTERNATIVE_GEOMETRY.md)

## GFX-001 · Persistent tile replay

```sh
./build/dre_tile_replay --iterations 101 --warmup 10 > tile-replay.csv
```

The replay compares complete repaint with scan-based invalidation at 1366×768. It checks every pixel and measures both clustered and scattered edits, including scene replacement. [Fixture and methodology](docs/research/TILE_REPLAY.md)

## GFX-002 · Exact chamber image damage

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --frames 480 \
  --damage-trace /tmp/cube-damage.csv
```

The benchmark times rendering, full copy, exact damage discovery and dirty-tile copy separately. The optional trace records coverage and checksums per transition. [Fixture and methodology](docs/research/CHAMBER_DAMAGE.md)

## GFX-003 · Projected damage

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --predict-damage --frames 480
```

The benchmark checks projected damage against every exact dirty tile and times prediction and copying separately. [Fixture and methodology](docs/research/PROJECTED_DAMAGE.md)

## GFX-004 · Region-limited redraw

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage --frames 240
```

The candidate clears and rasterizes only the predicted region, retaining the rest of the color and depth buffers. The benchmark requires bit-exact agreement with a full redraw on every frame. [Fixture and methodology](docs/research/REGIONAL_REDRAW.md)

## GFX-005 · Cached static projection

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --cache-projection --frames 240
```

The benchmark compares cached and uncached regional redraw with the full reference, including cold cache construction. [Fixture and methodology](docs/research/PROJECTION_CACHE.md)

## GFX-006 and GFX-007 · Spatial lookup and adaptive admission

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --index-projection --frames 128
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --adaptive-projection --cache-cycle 32 --frames 128
```

The first experiment measures ordered lookup of projected triangles. The second tests when the renderer should build, reuse or bypass that index. Both validate color and depth against full redraw. [Index methodology](docs/research/SPATIAL_PROJECTION.md), [admission methodology](docs/research/ADAPTIVE_PROJECTION.md)

## GFX-008 and MEM-001 · Static backdrop and plane restore

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --static-backdrop --frames 128
./build/dre_backdrop_copy --iterations 61 --warmup 10
```

The first experiment restores static color, depth and draw order in the predicted region before drawing animated boxes. The microscope compares two ways to copy those planes. [Backdrop methodology](docs/research/STATIC_BACKDROP.md), [copy methodology](docs/research/BACKDROP_COPY.md)

## GFX-009 · Lazy backdrop tiles

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --backdrop-tiles 32 --frames 64
```

The bounded candidate builds static tiles on demand and reports hits, misses, evictions, cold timing and byte-exact validation. [Fixture and methodology](docs/research/LAZY_BACKDROP.md)
