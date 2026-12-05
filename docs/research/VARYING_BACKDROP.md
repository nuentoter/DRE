# GFX-011 · Backdrop residency under varying redraw coverage

**Hypothesis.** When ordinary requests fit the tile budget, bypassing an occasional oversized request should preserve the tiles needed by the next ordinary frame. A small extension into uncached coverage should still benefit from reusing the tiles already resident.

The experiment applies the existing [GFX-010 shared fill and capacity bypass policies](SHARED_BACKDROP.md) to a changing request sequence. The control fills missing tiles with shared projection, including on requests larger than its budget. The candidate uses the same fill path and draws the requested rectangle directly when the request exceeds capacity. Both policies use a full redraw as the color and reciprocal-depth oracle.

The fixed camera and lighting of TC-002 keep the projection key stable while the cube moves. Every frame starts with the predicted damage rectangle. In each group of twelve frames, extend the fifth rectangle 32 pixels to the right and the ninth 192 pixels to the right, clipping at the image edge. The predicted damage remains covered throughout. The tenth frame measures the immediate return to the ordinary footprint. Four warmup transitions populate the ordinary area before the measured sequence begins again at tick 1.

Use the trace to group render times and tile counters by request type. Compare the first small extension with subsequent small extensions and compare the first frame following a large extension with other ordinary frames. Check requested tile counts before interpreting bypass behavior. The separate broad-region fallback can take precedence over capacity bypass, depending on image size and damage area.

See the [reference-machine results](results/GFX-011-M520.md) for commands, phase timings, memory and limitations.
