# GFX-008 · Retained static color and depth

**Hypothesis.** For a fixed camera and lighting, copying a small dirty rectangle from an opaque static backdrop can avoid enough static raster work to beat ordered projection replay. The gain must amortize the full backdrop build and additional memory.

Static backgrounds, depth-buffer composition and dirty restores are established techniques. The chamber experiment compares full reference redraw, uncached regional redraw, the [adaptive projection index](ADAPTIVE_PROJECTION.md), and a backdrop candidate. All follow the same scene sequence and predicted rectangle.

The backdrop stores the frontmost static color and reciprocal depth, plus the submission rank that won each depth sample. Box order supplies the ranks. Static tiles and surfaces come after the boxes, and retain their internal order during the static build. For a dirty rectangle, the candidate restores the three planes into the output and a scratch rank buffer, then rasterizes animated boxes in their original order. Equal-depth fragments use the smaller rank, so an earlier animated box can correctly beat a later static surface and an earlier animated winner stays in front of a later animated box. The rest of the image remains untouched.

The key includes scene identity and revision, camera, viewport, lighting and diagnostic mode. Key changes trigger ordinary full redraw. The candidate retains one static backdrop through incompatible motion. It uses ordinary drawing when damage exceeds one quarter of the frame, and it skips empty damage. After the full seed image, the first eligible sparse transition builds the backdrop. Camera and light movement therefore require no build while they continue invalidating the frame. The experimental allocation cap is 4096×2160 pixels and 8192 boxes. Allocation failure falls back to ordinary drawing. The caller increments the scene revision for edits and supplies all invalidated pixels.

The retained overhead is 16 bytes per framebuffer pixel across static color, reciprocal depth, static rank and scratch rank, plus animated indices and metadata. A restore reads and writes 12 bytes per dirty pixel. The renderer uses three row-wise bulk copies per row. The [MEM-001 microscope experiment](BACKDROP_COPY.md) measures an alternative on equivalent planes.

The warm replay rotates the order of its four paths and validates every color and depth bit. Timings cover prediction plus redraw. Restore, animated redraw and cold build have their own timing brackets. Cold trials seed the starting output and then allocate and build the backdrop inside the timed first sparse redraw. Camera and light cold-request trials measure the full fallback without a build. Scene sampling, comparing results and presentation are outside the measured intervals. The tests probe equal static/animated depth, earlier and later animated winners, view changes, light and camera invalidation. The experiment assumes opaque surfaces, local flat shading and the current depth convention. Blending, shadows and screen-space effects would need new invalidation or composition rules.

```sh
./build/dre_chamber_bench --mode TC-002 --size 640x480 --damage 16 --raster-damage \
  --static-backdrop --frames 128 --warmup 10 --damage-trace /tmp/backdrop.csv
```

See the [measurements](results/GFX-008-MEM-001-M520.md) for warm and cold costs.
