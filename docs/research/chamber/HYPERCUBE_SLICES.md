# Wave-driven hypercube slices

**Historical prototype.** The floating lab shapes were retired. The red 4D button now opens the [DRE-HYPER chamber](../HYPER.md).

Click the red **4D** button on the World Lab desk, or press **H**. Three phase-offset slices appear in the lab. The mode stays active on entry to another room, where the generator places one slice near the spawn view. **F8** freezes the waveform. When the tick is fixed, turning or walking reuses the generated mesh.

The source primitive is a tesseract with 16 vertices, 32 edges and eight cubic boundary cells. The generator rotates four-component vectors in the XW, YW and ZW planes. A separate two-tone waveform chooses the slice plane `w = s(t)`. Time drives these controls and remains independent of the fourth spatial coordinate. The generator intersects the edges with the plane once, groups the intersections by boundary cell, and triangulates each polygon in XYZ. Color identifies the source cell. The resulting triangles feed the existing CPU renderer. Authored room geometry and collision remain in place. The experimental surfaces are visual and non-solid.

A hyperplane cross-section of a rotated tesseract is an established visualization technique. DRE uses it here as a bounded geometry source. [Higher Dimensional Graphics](https://diglib.eg.org/bitstream/handle/10.1111/cgf142614/v40i2pp051-063.pdf) · [Four-Space Visualization of 4D Objects](https://hollasch.github.io/ray4/Four-Space_Visualization_of_4D_Objects.html)

## What could make it useful

- **Compact procedural animation.** A primitive, rotation parameters and phase offsets can describe many frames of changing geometry. Compare live slicing with a baked sequence at equivalent silhouettes and motion. A second control should be an ordinary 3D procedural mesh so the comparison isolates the value of the additional coordinate.
- **Shared geometry across instances.** Instances with the same slice state can reuse the same local mesh and translate it. Independent waveform phases give variation at the cost of more distinct meshes. Measure the cache hit rate and cost as the visible instance count rises.
- **Skip topology rebuilds between events.** The signed distances of the 16 rotated vertices to the slice determine which edges intersect. Between sign changes, cache the edge incidence and face order, and update intersection positions. A conservative stability check and a rebuild at degenerate cuts are part of the cost. Compare against the current full slice at vertices entering or leaving the plane.
- **Keep the room backdrop while slices move.** The current automatic pipeline redraws the room with the live slices. A later candidate could conservatively bound each slice's swept screen footprint between ticks, restore that region from retained color and depth, and replay only intersecting geometry. Compare per-frame color and depth against the full redraw, including camera movement and topology changes.
- **Gameplay through a spatial slice.** A level could use W as a player-controlled coordinate. One object could have a doorway in one slice and a wall in another. Collision would need its own validated slice or continuous bound before this could be used as a gameplay rule.

The current test checks finite, normalized surfaces and render repeatability at deterministic ticks. No speed advantage over a conventional 3D generator has been established. The automatic lab pipeline avoids static backdrop reuse while live slices are present. Explicit row bands and layered rendering remain available.

The X11 walkthrough at 640×480 clicked the physical 4D button, held the waveforms, selected Crowded Street, and walked from spawn through the opened far wall. The HUD showed 4D enabled after entering Street. The headless checks cover the shortened desk hit targets, reproducible slices, and the full walking route with the wall closed and open.

Verification used the [existing menu builds](RESEARCH_CATEGORIES.md#menu-validation). After clearing the center aisle, Release ran the full suite and the headless configurations reran the geometry and walking tests.

```sh
ctest --test-dir /tmp/dre-menu-layers-release --output-on-failure
ctest --test-dir /tmp/dre-menu-layers-debug -R '^(chamber_scenarios_and_projection|chamber_walking_collision)$' --output-on-failure
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-menu-layers-san \
  -R '^(chamber_scenarios_and_projection|chamber_walking_collision)$' --output-on-failure
```
