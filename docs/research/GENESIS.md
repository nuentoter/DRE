# Genesis implementation

The initial framebuffer pattern is a software-output diagnostic. Its benchmark times pattern generation, with ten warmup iterations and 120 measured iterations. It excludes checksum and presentation. Median averages the two middle observations for even sample counts. p95 and p99 use nearest rank. Hardware cache data describes CPU0.

The SDL2 laboratory uses an ARGB8888 CPU buffer, explicitly disables accelerated framebuffer emulation, blits to the window surface, and updates it. `--smoke` exits after one presented diagnostic pattern. CTest exercises that path with SDL's dummy video driver. See the [reference-machine report](results/GENESIS-M520.md) for X11 validation and build commands.

DRE-001B keeps framebuffer storage private so dimensions and storage cannot diverge, makes Linux cache enumeration tolerate sysfs iteration errors, and covers phase wraparound and percentile edge cases. The [computational microscope](MICROSCOPE.md) provides a separate experiment path.
