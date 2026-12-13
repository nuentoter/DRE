# Spectral Geometry Rendering (SGR)

Proposed independent CPU World Lab experiment. Represent implicit surfaces as sums of spatial Fourier modes with amplitude, wavevector and phase; extract an isosurface or use conservative bounded ray traversal. Prime-log frequencies are an optional experimental basis, not a proven physical model or performance advantage. Hilbert–Pólya is inspiration, not a dependency.

## Milestones
- SGR-001: analytic fields and deterministic reference sampling; sphere, periodic lattice and chamber fixture.
- SGR-002: selectable World Lab backend and controls for mode count, phase, threshold and frequency cutoff; compare against reference mesh and SDF.
- SGR-003: conservative gradient bounds, empty-region rejection, phase tables and incremental evaluation; audit first-hit depth and grazing rays.
- SGR-004: coefficient compression and adaptive frequency LOD; measure aliasing, temporal stability and reconstruction error.
- SGR-005: benchmark combinations with existing CMR phase tables, retained rendering and adaptive admission; report median/p95/p99 frame time, memory, image/depth error and failure cases on reference hardware. Reject regressions.

No implementation or performance results yet. Keep conventional backends available. Philosophical motivation: persistent patterns and relational geometry; distinguish this speculation from established Fourier mathematics.
