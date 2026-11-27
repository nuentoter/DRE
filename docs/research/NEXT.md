# Next research milestone

DRE-001B and DRE-002 are complete on the M 520 reference machine. The [microscope](MICROSCOPE.md) provides kernel experiments, and [The Throne Room v1](chamber/README.md) provides the CPU reference renderer and fixed visual fixtures.

The next bounded study should replay deterministic 2D tile updates with sparse, clustered and full-coverage changes. Compare a complete CPU repaint against dirty discovery, invalidation and persistent update as end-to-end paths. Check every output pixel and record temporal consistency across both small edits and scene replacement. Use the full repaint as the control and sweep dependency size and dirty coverage. Measure memory and bookkeeping alongside latency. Include a crossed comparison of direct sequential updates and scattered updates to test how much locality explains the GEN-007 crossover.

Repeat key measurements with independent seeds, a quiescent SMT sibling and additional compiler settings. Explore per-kernel counters before attributing timing differences to branch or cache events. Keep the chamber as the shared 3D control. Use its static and isolated-change scenarios when testing experimental renderers against the frozen images. Defer Fold and runtime code generation until workload results justify them.
