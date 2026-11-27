# DRE-001B on the Core i5 M 520

Measured 2026-11-27 on an Intel Core i5 M 520 at nominal 2.40 GHz (family 6, model 37, stepping 5), two physical cores and four logical CPUs. CPU0 reports 32 KiB L1 data, 32 KiB L1 instruction, 256 KiB unified L2 and 3 MiB shared unified L3. The machine has 8,111,947,776 usable RAM bytes and reported 4.8 GiB available during inspection, with no swap. Instruction support includes SSE, SSE2, SSE3, SSSE3, SSE4.1 and SSE4.2, with no AVX or AVX2. Full CPU flags are in each CSV. The Ironlake PCI graphics device is Intel 8086:0046.

Archcraft image 2026.08.01 runs Linux 7.2.14-arch1-1 x86-64. Tools were GCC 16.2.1 (20260810), Clang 23.1.4, CMake 4.4.5, Ninja 1.13.2 and SDL2 2.32.74. Measurement used GCC Release with `-O3 -DNDEBUG -std=c++20`, no architecture override, plus `-ffp-contract=off -fno-lto` for research code and `-fno-tree-vectorize` for the kernel translation unit. Default workloads were pinned to logical CPU 1. Its SMT sibling, CPU 3, was left available to the OS. Turbo was enabled. This was a development machine with background activity and uncontrolled clock and temperature. Both repeated runs used the same seed. Tail measurements varied substantially.

## Validation and reproduction

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 2
ctest --test-dir build --output-on-failure
cmake -S . -B /tmp/dre-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF
cmake --build /tmp/dre-debug -j 2
ctest --test-dir /tmp/dre-debug --output-on-failure
xvfb-run -a -s '-screen 0 1366x768x24' env SDL_VIDEODRIVER=x11 ./build/dre_lab --smoke
cmake -S . -B /tmp/dre-gcc-san -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF \
  '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie' \
  -DCMAKE_EXE_LINKER_FLAGS=-no-pie
cmake --build /tmp/dre-gcc-san -j 2
env -u LD_PRELOAD ctest --test-dir /tmp/dre-gcc-san --output-on-failure
env -u LD_PRELOAD /tmp/dre-gcc-san/dre_microscope --iterations 3 --warmup 1
taskset -c 1 ./build/dre_bench
taskset -c 1 ./build/dre_microscope --iterations 101 --warmup 10 --seed 12345 > run1.csv
taskset -c 1 ./build/dre_microscope --iterations 101 --warmup 10 --seed 12345 > run2.csv
perf stat -x, -e instructions:u,branch-misses:u,cache-misses:u -- \
  taskset -c 1 ./build/dre_gen004 --iterations 101 --warmup 10 --seed 12345
```

The starting revision (`2b052a0`) built with `-DCMAKE_BUILD_TYPE=Release` in `/tmp/dre-original-release` and with `-DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF` in `/tmp/dre-original-debug`. Both passed 2/2 CTests. The final Release passed 6/6, including SDL dummy software presentation. Debug headless and GCC ASan/UBSan headless each passed 5/5. The GCC-sanitized suite also passed all default-size workloads with three samples and one warmup. All eight standalone drivers returned the expected experiment ID on `--size 7 --iterations 2 --warmup 0`. Xvfb X11 presentation passed outside the sandbox after the sandboxed attempt returned `x11 not available`. Physical monitor presentation was untested.

The initial Clang ASan/UBSan run using `-DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer'` failed before test output. A trivial sanitized Clang program also exited with signal 11 in that environment. The GCC sanitizer build identified an ASan runtime load-order problem. It passed when the test process started outside the sandbox with inherited `LD_PRELOAD` removed.

The final 1366×768 pattern-generation diagnostic took 2.237/3.625/4.417 ms median/p95/p99. It used 4,196,352 pixel bytes, 10 warmups and 120 samples. Its checksum, 584598238564154880, matched the original executable. These timings exclude validation and display. The original executable used different percentile definitions and ran under different load.

## Experiment results

Both exports contain 48 passing rows across 24 cases. Checksums and error bounds agreed across repeats. The table reports median/p95/p99 in microseconds per full pass in run 1, and the control median divided by the candidate median for each run. Ratios below one favor the control. Setup times, payload bytes, error, checksums and machine metadata are in the exports. [Run 1 CSV](M520-run1.csv), [run 2 CSV](M520-run2.csv).

| Experiment | Work items | Control / candidate | Control µs | Candidate µs | Median ratio, runs 1 / 2 |
|---|---:|---|---:|---:|---:|
| GEN-001 add | 131,072 | serial_chains / interleaved_chains | 134.46/232.66/283.08 | 45.14/93.91/134.68 | 2.98 / 2.43 |
| GEN-001 multiply | 131,072 | serial_chains / interleaved_chains | 228.49/293.32/319.46 | 56.18/71.37/141.02 | 4.07 / 3.62 |
| GEN-001 divide | 131,072 | serial_chains / interleaved_chains | 984.85/1,121.09/1,169.21 | 993.88/1,100.27/1,139.55 | 0.99 / 1.00 |
| GEN-002 affine | 262,147 | float32 / q16_16 | 468.50/912.01/1,200.26 | 610.11/1,052.51/1,262.83 | 0.77 / 0.78 |
| GEN-003 indexed_read | 2,048 | sequential_indices / shuffled_indices | 3.07/3.91/4.15 | 3.53/4.31/4.76 | 0.87 / 1.05 |
| GEN-003 indexed_read | 16,384 | sequential_indices / shuffled_indices | 12.48/16.56/18.94 | 18.66/27.52/43.51 | 0.67 / 0.67 |
| GEN-003 indexed_read | 262,144 | sequential_indices / shuffled_indices | 452.03/975.47/1,702.12 | 1,848.29/5,276.94/7,050.10 | 0.24 / 0.30 |
| GEN-003 indexed_read | 2,097,152 | sequential_indices / shuffled_indices | 3,518.28/5,930.65/6,396.93 | 29,941.78/46,435.21/58,385.94 | 0.12 / 0.13 |
| GEN-004 clustered | 262,147 | branch / mask | 226.55/362.52/429.64 | 290.31/462.52/547.78 | 0.78 / 0.81 |
| GEN-004 random | 262,147 | branch / mask | 1,450.54/1,638.20/1,705.62 | 338.22/542.98/576.17 | 4.29 / 3.07 |
| GEN-005 unaligned_transform | 262,147 | scalar / sse2 | 370.92/582.09/625.64 | 287.93/464.09/489.74 | 1.29 / 1.25 |
| GEN-006 two_of_four_fields | 1,024 | aos / soa | 1.09/1.09/1.20 | 1.08/1.08/1.19 | 1.01 / 0.93 |
| GEN-006 two_of_four_fields | 16,384 | aos / soa | 21.83/28.16/34.70 | 18.87/22.77/25.66 | 1.16 / 1.05 |
| GEN-006 two_of_four_fields | 1,048,576 | aos / soa | 3,738.94/4,628.44/5,408.25 | 2,438.72/3,151.38/3,295.17 | 1.53 / 1.56 |
| GEN-007 dirty_0pct | 65,537 | full / incremental | 1,068.47/1,388.84/1,415.77 | 0.06/0.29/0.36 | 17233.44 / 22962.37 |
| GEN-007 dirty_1pct | 65,537 | full / incremental | 1,083.22/1,364.65/1,519.54 | 30.51/90.16/108.25 | 35.50 / 52.16 |
| GEN-007 dirty_10pct | 65,537 | full / incremental | 991.29/1,233.07/1,355.57 | 173.79/284.17/428.87 | 5.70 / 3.72 |
| GEN-007 dirty_50pct | 65,537 | full / incremental | 1,063.12/1,444.98/1,585.30 | 828.14/1,182.92/1,465.73 | 1.28 / 1.15 |
| GEN-007 dirty_100pct | 65,537 | full / incremental | 1,158.68/1,608.77/1,706.84 | 1,704.97/2,321.80/2,931.67 | 0.68 / 0.65 |
| GEN-008 reuse_0pct | 65,537 | recompute / memoize | 1,017.44/1,260.08/1,345.47 | 1,192.16/2,018.57/2,550.31 | 0.85 / 0.60 |
| GEN-008 reuse_25pct | 65,537 | recompute / memoize | 1,211.13/1,555.74/2,040.57 | 1,672.18/2,846.75/4,039.50 | 0.72 / 0.70 |
| GEN-008 reuse_50pct | 65,537 | recompute / memoize | 1,409.03/3,012.15/3,682.15 | 1,483.52/4,008.94/5,075.93 | 0.95 / 0.94 |
| GEN-008 reuse_90pct | 65,537 | recompute / memoize | 1,106.85/1,379.27/1,478.40 | 289.87/425.70/458.22 | 3.82 / 3.33 |
| GEN-008 reuse_100pct | 65,537 | recompute / memoize | 1,311.11/1,516.58/1,847.57 | 121.61/182.66/208.36 | 10.78 / 9.18 |

### Findings and decisions

- **GEN-001** · Interleaving improved the add and multiply fixtures in both runs. Run 1 amortized add cost was 1.03 → 0.34 ns/op, multiply 1.74 → 0.43 ns/op and divide 7.51 → 7.58 ns/op. Investigate divide separately with register-only loops and reliable cycle counts before drawing instruction-level conclusions.
- **GEN-002** · Q16.16 met the error budget, with maximum absolute error of 2.4414 × 10⁻⁵ versus 3.8147 × 10⁻⁷ for float32. It was slower in both runs. Retain float32 for this operation unless a separate requirement justifies fixed point.
- **GEN-003** · At 16 KiB the result changed direction across runs. At 16 MiB, indexed sequential reads took 3.52 ms versus 29.94 ms for shuffled reads in run 1, with a similar ratio in run 2. Favor locality and measure representative indirection when arranging state.
- **GEN-004** · Masking won for random outcomes and lost for clustered outcomes. Release disassembly showed a data-dependent conditional jump in the branch kernel and only loop-control jumps in the mask kernel. Choose based on outcome patterns and selected-work cost. The separate `perf stat` command measured 1,001,777,316 user instructions, 14,597,956 user branch misses and 70,628 user cache misses at 100% running time. It covered the entire GEN-004 process, including both variants, both cases, setup and reporting. Per-variant counter attribution is unavailable. An initial multi-event `perf stat` probe returned zero cycles with 7.24% running time, so cycles are omitted. [Counter output](M520-perf-gen004.txt).
- **GEN-005** · SSE2 reduced the unaligned transform median from 371 to 288 µs in run 1. Preserve the scalar fallback and compare against compiler auto-vectorization before generalizing.
- **GEN-006** · SoA gained about 1.5× at 1,048,576 items in both runs. The 1,024-item result changed direction. Prefer testing SoA for large passes that touch few fields, and measure any layout conversion separately.
- **GEN-007** · The incremental kernel led up to 50% dirty, but lost once every item was dirty. Its 0% observation is dominated by timing and call overhead. The crossover lies somewhere in the tested 50–100% interval for this fixture. Measure dirty detection and realistic index locality before choosing a cutoff.
- **GEN-008** · Memoization lost through 50% reuse and led at 90% and approximately 100%. At zero reuse, its table added 524,296 bytes with no hits. Treat reuse, key distribution, computation cost and invalidation as inputs to the decision.

See the [experiment specification](../MICROSCOPE.md) for the hypotheses, controls, correctness checks, memory costs and failure conditions. A deterministic 2D tile replay is the next test of whether the observed locality and invalidation tradeoffs hold once dirty discovery and presentation inputs are part of the workload.
