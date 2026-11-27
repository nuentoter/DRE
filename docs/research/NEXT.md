# Next research milestone

The [microscope](MICROSCOPE.md) provides kernel experiments. [The Throne Room v1](chamber/README.md) supplies the full-redraw control and frozen scenes. The interactive [outdoor rooms](chamber/OUTDOOR_ROOMS.md) remain available for stress testing.

[GFX-001](TILE_REPLAY.md) through [GFX-004](REGIONAL_REDRAW.md) established exact persistent redraw. [GFX-005](PROJECTION_CACHE.md) through [GFX-007](ADAPTIVE_PROJECTION.md) tested projection reuse, indexing and admission. [GFX-008](STATIC_BACKDROP.md) measured full static backdrop restore, and [MEM-001](BACKDROP_COPY.md) isolated the copy kernel. [GFX-009](LAZY_BACKDROP.md) measured a bounded lazy backdrop tile cache and exposed the cost of fitting fewer tiles than one request needs. [GFX-009 results](results/GFX-009-M520.md)

GFX-010 should test building a batch of missing backdrop tiles from shared static projection. Compare a single projected command stream routed to the missing tiles, using the existing ordered index where it helps, against the GFX-009 control that projects the scene once per miss. Measure work per miss, cold latency, retained memory and full-image equality. Also test bypassing lazy restore when the request exceeds the resident tile budget. Separate predictable capacity churn from genuinely new tile coverage.

Keep Fold and runtime code generation deferred until workload evidence justifies them.
