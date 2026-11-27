# MEM-001 · Three-plane backdrop restore

**Hypothesis.** A fused per-pixel loop may reduce per-row call overhead on narrow rectangles, while the standard library's bulk copy may perform better on wide rectangles.

Loop fusion and bulk copying are established techniques. This standalone microscope driver compares the same source and destination layout used by [GFX-008](STATIC_BACKDROP.md). The control copies color, depth and rank as three row spans. The candidate copies the same three values in one loop. Both use a 1366-pixel stride and a 768-row source image. Four centered rectangles cover 16×16, 128×96, 512×384 and 1366×768. The source is deterministic under the recorded seed. Float inputs are exact binary fractions. Each trial validates both outputs and compares every restored value to the source, including float bits, before folding the checksum.

Both variants read and write 12 bytes for each copied pixel. Each pair member's source and destination total 25,178,112 bytes of retained payload. The benchmark times copying alone. Initialization, full-buffer equality, source checksums and output are outside timing. The standard library and compiler can select optimized copy implementations. Warm reads and validation can affect cache state, and these rectangle tests do not include rasterization or presentation.

```sh
./build/dre_backdrop_copy --iterations 61 --warmup 10 --seed 12345
```

`--size` sets one centered rectangle width with height capped at 768. See the [measurements](results/GFX-008-MEM-001-M520.md) for the tested crossover.
