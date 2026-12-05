# DRE-P and DRE-E research prototypes

DRE-P renders ratio-derived spheres. DRE-E renders convex solids described by six half-spaces. Both use perspective primary rays, nearest-hit selection, Lambert shading, and whole-frame reuse keyed to the immutable scene snapshot, camera, and engine.

From the DRE repository root, configure and build with CMake and Ninja.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run `build/research/dre-math/dre_math_lab` to open the SDL2 software preview. **P** and **E** select the engine, **Space** toggles animation, **R** toggles reuse, and **Escape** exits. The root `DRE_DISPLAY` option controls the preview. The standalone build uses `cmake -S research/dre-math -B build-math` with optional `-DDRE_MATH_DISPLAY=ON`.

Run `build/research/dre-math/dre_math_bench 320 240` or supply another resolution. The benchmark writes CSV to standard output and two PPM images to the working directory. Each sample renders all 36 objects with reuse disabled, and checksums are verified outside the timed interval. The image fixtures differ between the engines, so their timings describe separate workloads.

The branch's original [320×240](benchmark.csv) and [640×480](benchmark-640.csv) results came from a Xeon Platinum 8573C with GCC 14.2 and CMake Release defaults. They use one thread, three warmups, 15 samples, and nearest-rank p95 and p99. Memory figures cover the frame buffer. Hardware counters, total memory, equivalent-geometry controls, and image-error bounds are pending. Analytic ray–sphere intersection, convex half-space clipping, procedural geometry, and framebuffer caching are established techniques.

General construction DAGs, CSG, partial dirty-region reuse, spatial acceleration, and World Lab integration remain future work.
