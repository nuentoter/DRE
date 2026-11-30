# DRE roadmap

- [x] DRE-001 Genesis: build, hardware detection, software output, timing and tests.
- [x] DRE-001B Genesis validation and computational microscope: GEN-001 through GEN-008, with [reference-machine data](docs/research/results/GENESIS-M520.md).
- [x] DRE-002 CPU reference renderer and [The Throne Room v1](docs/research/chamber/README.md), with interactive and headless TC-001–008 scenarios and frozen reference images.
- [ ] DRE-003 Graphics workloads for the computational microscope
  - [x] GFX-001 [Persistent 2D tile replay](docs/research/TILE_REPLAY.md)
  - [x] GFX-002 [Exact chamber image damage and output-copy costs](docs/research/CHAMBER_DAMAGE.md)
  - [x] GFX-003 [Geometry-derived invalidation checked against exact image damage](docs/research/PROJECTED_DAMAGE.md)
  - [x] GFX-004 [Region-limited chamber rendering against full redraw](docs/research/REGIONAL_REDRAW.md)
  - [x] GFX-005 [Reuse projected static geometry during verified regional redraw](docs/research/PROJECTION_CACHE.md)
  - [x] GFX-006 [Ordered spatial lookup for cached projected triangles](docs/research/SPATIAL_PROJECTION.md)
  - [x] GFX-007 [Adaptive admission for indexed projection](docs/research/ADAPTIVE_PROJECTION.md)
  - [x] GFX-008 [Regional restore from a retained static color/depth backdrop](docs/research/STATIC_BACKDROP.md)
  - [x] MEM-001 [Three-plane backdrop restore kernels](docs/research/BACKDROP_COPY.md)
  - [x] GFX-009 [Lazy static backdrop tiles with a bounded memory budget](docs/research/LAZY_BACKDROP.md)
  - [ ] GFX-010 Shared static projection for batches of missing backdrop tiles
- [ ] DRE-004 Mathematical alternatives
- [ ] DRE-005 Memory architecture
- [ ] DRE-006 Alternative geometry
  - [x] [HYP-001 Hypergeometry data, CPU adapter, and exact mesh cache](docs/research/HYPER.md)
  - [x] [HYP-SCENE-002 Dimensional Passage](docs/research/HYPER_PASSAGE.md) with conservative W-sweep collision
  - [ ] HYP-SCENE-003 expanded differential geometry and topology-event stress tests
- [ ] DRE-007 Persistent visual memory
- [ ] DRE-008 Differential projection
- [ ] DRE-009 Adaptive reconstruction
- [ ] DRE-010 Predictive visibility
- [ ] DRE-011 Event-driven illumination
- [ ] DRE-012 Computational scheduler
- [ ] DRE-013 Hybrid representation selection
- [ ] DRE-014 Self-specializing computation
- [ ] DRE-015 Fold
- [ ] DRE-016 Open-world demo

C++20, Linux x86-64, CMake/Ninja, SDL2 software framebuffer. Initial target 1366x768 at 30 FPS on 4 GB systems, not a measured claim. Each experiment must record hypothesis, control, hardware, timing percentiles, memory, image error, temporal stability and failure conditions. License pending.
