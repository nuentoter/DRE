# GFX-017 · Packed reciprocal-depth interpolation

The hypothesis is that two-wide SSE2 interpolation and depth comparisons reduce covered-span time on the Core i5 M 520. The control is scalar covered-span rasterization with [GFX-016 camera-ray reuse](STONE_RAYS.md) enabled. The candidate changes depth interpolation and comparisons in the same renderer. SIMD rasterization is established practice.

Each SIMD lane starts at one integer edge value converted to double. Under the 4096-pixel and 256-subpixel bounds, projected coordinates are at most 2^20 and edge values stay well below the 2^53 exact-integer limit for doubles. Adding the exact two-pixel step preserves the scalar edge values. Each lane evaluates the same three products and two ordered additions, rounds to float, and applies the same depth comparison before a color and depth write. Both builds disable floating-point contraction. The candidate uses registers and scalar locals without any scratch buffer or persistent allocation.

The experiment is opt-in through `DRE_CHAMBER_PACKED_DEPTH`. SSE2 is part of the x86-64 baseline. Builds without x86-64 SSE2 compile the scalar path. Wireframe, the row-block experiment, owner-tracked draws, the original raster control and odd tails use scalar interpolation.

## Reproduction

```sh
for packed in OFF ON; do
  build=/tmp/dre-gfx017-release-$packed
  cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DDRE_DISPLAY=ON -DDRE_CHAMBER_RASTER_CONTROL=OFF \
    -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH="$packed"
  cmake --build "$build" -j 3
done

out=/tmp/dre-gfx017-runs
mkdir -p "$out"
run() {
  name=$1 packed=$2 tick=$3 frames=$4
  taskset -c 1 perf stat -x, -e cycles:u,instructions:u -o "$out/$name.perf" -- \
    "/tmp/dre-gfx017-release-$packed/dre_chamber_bench" --room labyrinth --mode TC-007 \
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

The deterministic TC-007 route includes the gate crossing and the chamber reveal. Render timing includes clear, geometry, coverage, depth and material resolve. It excludes setup, state sampling, checksums and SDL presentation. The median averages the middle samples and p95 and p99 use nearest rank. Process user cycles and instructions include warmup, setup and checksums.

## Results

The reference machine is a Core i5 M 520 with 7.6 GiB RAM. Both binaries used GCC 16.2.1 and C++20 with `-O3 -DNDEBUG` and `-ffp-contract=off` for the scene and renderer. Samples ran on logical CPU 1 with turbo enabled and the `schedutil` governor. The Release build path for these runs was `/tmp/dre-span-release`. The scalar executable was copied to `/tmp/dre-gfx017-control` before reconfiguring the build with packed depth enabled.

| Range | Kernel | Median, ms | p95, ms | p99, ms |
|---|---|---:|---:|---:|
| Full route, pair 1 | Control | 16.67 | 20.60 | 23.74 |
| Full route, pair 1 | Candidate | 15.69 | 19.04 | 22.36 |
| Full route, pair 2 | Candidate | 15.74 | 20.25 | 23.80 |
| Full route, pair 2 | Control | 16.63 | 20.18 | 23.28 |
| Gate | Control | 18.80 | 20.83 | 25.30 |
| Gate | Candidate | 18.46 | 20.96 | 24.92 |
| Reveal | Candidate | 15.36 | 17.54 | 18.91 |
| Reveal | Control | 16.53 | 20.94 | 25.87 |

All pairs matched in render work, persistent scene plus renderer payload (2,737,424 bytes), and both color and reciprocal-depth sequence checksums. The full-route checksums were `12602441519705390341` and `12877506019699006974`, respectively. [Raw measurements](results/GFX-017-M520.csv)

Full-route median fell 5.9% and 5.3%, and retired user instructions fell 8.3% in both pairs. User cycles fell 5.2% and 4.4%. Route p95 fell 7.5% in the first pair and rose 0.4% in the reverse-order pair. Gate p95 rose 0.6% and reveal p95 fell 16.3% in single comparisons. Both candidate route p95 values exceeded the 16.67 ms CPU budget. The experiment remains opt-in. Interactive frame intervals remain unmeasured.

## Verification commands

```sh
ctest --test-dir /tmp/dre-span-release --output-on-failure
cmake -S . -B /tmp/dre-gfx011-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON
cmake --build /tmp/dre-gfx011-debug -j 2
ctest --test-dir /tmp/dre-gfx011-debug --output-on-failure
cmake -S . -B /tmp/dre-gfx011-san -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DDRE_DISPLAY=OFF -DDRE_CHAMBER_STONE_RAYS=ON -DDRE_CHAMBER_PACKED_DEPTH=ON \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gfx011-san -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 \
  ctest --test-dir /tmp/dre-gfx011-san --output-on-failure
```

Eighteen snapshot pairs matched byte for byte. Run the two binaries with `--size` set to 319x241 and 4096x259, `--tick` set to 65, 720 and 1440, and `--view` set to shaded, depth and wireframe. Use `--snapshot FILE` to write each image and `cmp` to compare it with its counterpart.

Release passed 39/39, including SDL software smoke tests with the dummy video driver. Headless Debug and ASan/UBSan each passed 33/33. Leak detection was disabled for the sanitizer run. Ninja recovered from a truncated dependency log warning during the Release rebuild.
