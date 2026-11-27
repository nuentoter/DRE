# Next research milestone

DRE-001B is complete on the M 520 reference machine. Start with the [microscope specification](MICROSCOPE.md) and [recorded measurements](results/GENESIS-M520.md).

The next bounded study should replay deterministic 2D tile updates with sparse, clustered and full-coverage changes. Compare a complete CPU repaint against dirty discovery, invalidation and persistent update as end-to-end paths. Check every output pixel and record temporal consistency across both small edits and scene replacement. Use the full repaint as the control and sweep dependency size and dirty coverage. Measure memory and bookkeeping alongside latency. Include a crossed comparison of direct sequential updates and scattered updates to test how much locality explains the GEN-007 crossover.

Repeat key measurements with independent seeds, a quiescent SMT sibling and additional compiler settings. Explore per-kernel counters before attributing timing differences to branch or cache events. Hold full 3D, Fold and runtime code generation until the next workload provides evidence for a useful abstraction.
