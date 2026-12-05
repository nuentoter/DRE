# TC-001 · The Throne Room

The Throne Room is DRE's shared 3D fixture. Version 1 fixes the chamber dimensions, materials, geometry, camera and light trajectories, seeds, timing convention, and two reference images. Keep this fixture and its captures when adding complexity. Give any changed scene, material, motion, or image convention a new fixture version and its own captures.

## Version 1 specification

World coordinates use +X right, +Y up and +Z toward the throne from the entry. The interior spans X = −6…6, Y = 0…6 and Z = 0…20. The checkerboard has 240 one-unit tiles at Y = 0. Five stone slab boxes form the four walls and the ceiling. Six square stone pillars with bases and caps are at X = ±4.4 and Z = 5, 10.5 and 16. Against the far wall, a throne with red cushions sits on a three-tier dais centered near Z = 18. The suspended teal cube is centered at (−1.6, 2.38, 9.2), with edge length 1.34 and rest yaw 0.38 rad. The room has 34 boxes and 240 tiles. The material colors and assembly dimensions are specified in the [scene builder](../../../src/chamber/scene.cpp).

The starting camera is at (0, 2.2, 2.1) with yaw 0, pitch −0.075 rad, vertical FOV 60°, near plane 0.1 and far plane 60. The stationary warm light is at (0, 5.3, 13). The optional cool light follows a horizontal ellipse at Y = 3.7. Scripted camera, cube and light use periods of 480, 240 and 300 ticks respectively, at a nominal 60 ticks per second. The starting tick is zero. State is sampled by integer tick, so the same tick can be reached by replay or by seeking directly. The interactive scripted view advances one tick per presented frame. Free camera input is wall-clock driven and is intended for exploration.

| Mode | Scripted camera | Rotating cube | Moving light | Extra geometry |
|---|:---:|:---:|:---:|---|
| TC-001 | — | — | — | — |
| TC-002 | — | ✓ | — | — |
| TC-003 | ✓ | — | — | — |
| TC-004 | — | — | ✓ | — |
| TC-005 | ✓ | ✓ | — | — |
| TC-006 | — | ✓ | ✓ | — |
| TC-007 | ✓ | ✓ | ✓ | — |
| TC-008 | ✓ | ✓ | ✓ | 0–4,096 rotating boxes |

TC-008 defaults to 256 extra boxes. Its unsigned LCG starts at seed 12345 and consumes five outputs per box for the three center coordinates, one size and one phase. Box positions are fixed. Each box rotates about Y with a seeded phase offset relative to the main cube. Seeds affect only TC-008.

## Reference image contract

The [scene interface](../../../include/dre/chamber/scene.hpp) exposes boxes, floor tiles, camera parameters, lights, and time-sampled state independently of the [CPU reference renderer](../../../src/chamber/reference.cpp). Future implementations can consume these directly. Box orientation uses the shared `box_yaw` convention. Cameras look along +Z at zero yaw and pitch.

The control draws opaque polygon faces with a CPU color buffer and float reciprocal-depth buffer. It culls backfaces, clips convex faces to all six view-frustum planes, projects in perspective, triangulates by a fan, and tests integer edge functions at pixel centers with eight subpixel bits and a top-left rule. Screen-space interpolation uses reciprocal camera-space Z. Depth tests keep the closest fragment, with equal floating-point depths retaining the first submitted fragment. Shading is constant per face and uses per-channel ambient plus attenuated Lambertian lighting at the face center. It includes no shadowing. The buffer is eight-bit RGB with opaque alpha, with no antialiasing or color-management transform.

The renderer accepts finite, room-scale scene coordinates, positive extents and finite light/state values. Scripted benchmark cameras follow their frozen paths. The interactive camera supports walking collision and gravity. Numerical behavior at coverage boundaries may depend on compiler and math library outside the verified platforms. The existing captures stay fixed when evaluating such differences.

## Run and compare

```sh
./build/dre_chamber --mode TC-001 --size 640x480
./build/dre_chamber_bench --mode TC-007 --size 800x600 --tick 137 --frames 101 --warmup 10
./build/dre_chamber_bench --mode TC-008 --objects 512 --seed 12345 --size 1366x768
./build/dre_chamber_bench --mode TC-007 --size 320x240 --tick 137 --snapshot /tmp/chamber.ppm
python3 tools/compare_chamber.py docs/research/chamber/v1/TC-007-t137.ppm /tmp/chamber.ppm
```

Choose **Throne Room v1** and a microscope experiment from the [World Laboratory menu](WORLD_LAB.md). Its scenario setting cycles through TC-001 to TC-008. **Play** is enabled after choosing a room, and a research experiment is optional. Press **0–9** to select a room and **Backspace** to clear the experiment. Click a row, or use **Tab** to move between groups, arrow keys to move within a group, and **Enter** to select. The scenario setting uses the left and right arrows. The chamber starts in CLIP walking mode and captures the mouse when the window system allows it. Click inside to recapture it. Arrow keys and left-button mouse drag also support looking. Press **F9** to view the selected experiment's results or return to the room. **Esc** returns to the menu and releases the mouse. An explicit `--mode` opens a chamber directly.

Use **F11/F12** or click a category tab to browse the [research categories and rankings](RESEARCH_CATEGORIES.md). GEN-001–008, MEM-001 and GFX-001 run in the background with seven samples and two warmups, then report validated control and candidate medians. HD-001 and FX-001 show live controls. Recorded research entries display reference measurements. Use the left and right arrows to page through longer results. Interactive rendering can affect local preview timings. Use the standalone microscope for controlled measurements and CSV output.

The CLI accepts dimensions between 1 and 4096 per axis. In the window, [**0** returns to World Lab](WORLD_LAB.md#world-lab-portal-hub), **1–9** switch rooms, **F4** cycles detail in [TC-03 through TC-06](WORLD_LAB.md#tc-03-through-tc-06), [**F5–F8** switch live rendering settings](WORLD_LAB.md#live-render-comparisons), [**F2** toggles NPCs and **F3** changes their detail](WORLD_LAB.md#room-inhabitants), **F9** opens results, **F10** or **V** cycles shaded, depth and wireframe, **Tab** toggles scripted and free camera, **WASD** moves, **F1** toggles CLIP and NOCLIP, **Q/E** descend and ascend in NOCLIP, arrow keys or captured mouse look, **M** toggles mouse capture, **R** resets and **Esc** returns to the main menu. Depth maps camera-space Z to grayscale. Wireframe shows depth-tested edges of the clipped, triangulated faces on a dark fill. Computational activity, persistent reuse, invalidation and visual error have reserved diagnostic identifiers for future implementations.

The live overlay reports smoothed frame interval and FPS, current CPU render latency, renderer and scenario, box/tile/rasterized triangle counts, tested bounding-box samples, covered samples and depth writes. Its memory estimate is owned scene and color/depth buffer payload. It excludes SDL surfaces, allocator metadata, and process overhead.

Headless CSV uses the same scenario state; warmup does not shift the measured tick range. Render timing includes buffer clears, clipping, shading, rasterization and counters. Simulation sampling, framebuffer checksums, reporting, overlay and presentation are outside timing. The work counters sum across measured frames, and payload bytes describe scene and renderer storage. Benchmark checksums cover the measured sequence. Use matching tick, resolution, seed, stress count and view when comparing renderer output.

Snapshots are overlay-free P6 RGB. CTest byte-compares [TC-001 at tick 0](v1/TC-001-t000.ppm) and [TC-007 at tick 137](v1/TC-007-t137.ppm) at 320×240. The comparison tool reports differing pixels, maximum absolute channel error, mean absolute channel error and RMS channel error in stored RGB units. It requires equal dimensions and defaults to exact comparison. A caller can pass `--max-channel-error` for an explicitly chosen tolerance.

Timing and validation results are in the [M 520 report](M520.md).

## Interactive movement

CLIP uses a vertical character collider with a 0.24-unit radius and 1.78-unit standing height. The eye stays 1.68 units above the character's feet. Walls, buildings, trunks, props and terrain support or block movement. The controller handles short steps up to 0.36 units, slides along walls and follows the triangulated forest floor. Looking upward or down does not affect walking direction.

Walking uses a fixed 120 Hz kinematic update. Unsupported feet accelerate downward at 9.81 units/s², with a 20 units/s terminal speed and a floor-height crossing test for landing. There is no physics library, jump, or player-driven rigid-body motion. Collidable boxes use their current scene yaw. The controller uses a center sample on ground triangles and an upright collider against boxes. Foliage and fruit geometry are decorative, and road markings and windows are pass-through surfaces.

NOCLIP preserves free flight, with **Q/E** for vertical movement. Returning to CLIP keeps the camera position when it fits. The character then settles onto a nearby support or falls. An invalid position inside a solid or a fall below the scene resets to spawn. **Tab** switches to the original scripted camera, which follows its fixture without collision.
