# DRE World Laboratory

Build and launch the SDL2 software application from the repository root.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DDRE_DISPLAY=ON
cmake --build build -j 2
./build/dre_chamber --size 640x480
```

Choose **World Lab** to choose a level through the far wall, or choose a destination room and a microscope experiment. Then select **Play**. **4** enters The Throne Room and **5** enters The Labyrinth from a running session. Use **WASD** and the mouse to walk and look, **Tab** to switch between free exploration and the scripted camera, **O** to open or close the Labyrinth gate in free exploration, and **Esc** to return to the menu. The room and scenario can also be selected from the command line.

```sh
./build/dre_chamber --room throne --mode TC-007 --size 640x480
./build/dre_chamber --room labyrinth --mode TC-007 --maze-size 16 --size 640x480
```

The room IDs below name environments. The existing `--mode TC-001` through `TC-008` values select scenarios inside a room.

<a id="world-lab-portal-hub"></a>

## World Lab destination wall

**World Lab** is the first room in the start menu. Choose it and press **Play**, press **0** from a running room, or launch directly with `./build/dre_chamber --room lab`.

The unified console is on the left of the entry aisle. Its inset **Destination** screen shows the selected room, scenario, experiment, and far-wall status. Use the matching arrows beside each line to cycle the selection. The **Graphics** banks sit to the right of the screen. Aim at a step and click to select it, or hold the button and drag along one rail. The active step is lit in the bank’s color, and the label beneath the rail gives its value. The red **4D** button opens Hypergeometry.

The graphics controls can be combined independently. For example, select stone texture, banded shine, medium relief, and 75% scale together. Each control with competing choices, such as the shine model or render pipeline, selects one step at a time. Live selections for NPCs, shading, textures, shine, view, and tick also apply when you walk through the far wall. The mesh rail sets the selected destination's geometry density and becomes available when you choose TC-03 through TC-06. Render scale, pipeline and exact reuse are shared across the session. The lab stone relief control affects the lab.

The **Top 5 Presets** panel sits on the right of the entry aisle. Aim at **SET** beside a profile and click to apply it. The amber lamp shows when the current graphics settings match that preset. You can still adjust individual settings at the main console. Presets set shaded view, full shading, authored texture, shine off, and exact frame reuse on, plus the scale, pipeline and relief printed on each row. NPCs, destination mesh and simulation time remain independently adjustable. [Preset benchmarks](LAB_PRESETS.md)

Press **E** near the unified console or click **Setup Menu** for the full-screen alternative. **Tab** switches between Graphics and Destination, and **Esc** returns to the lab.

Select a room or experiment to open the far wall. Its marquee shows the selected entry. A room shows geometry around its arrival position, while a CMR fixture or alternative geometry engine shows a small image from its own renderer. Walk through the wall to enter. The experiment list includes Genesis, the renderer studies, CMR fixtures, Hypergeometry, and the new geometry engines. In the hub, **G** or **F9** opens the selected entry's results. Return from a reference room with **0** or from an alternative engine with **Esc**. [Alternative geometry and portal controls](../ALTERNATIVE_GEOMETRY.md)

The SDL X11 walkthrough selected Dimensional Passage at the integrated Destination screen, toggled NPCs on the adjacent rail, and opened Hypergeometry with the red 4D button. Headless tests aim at every detent and selector and check that the integrated screen changes with the selection. The readout regression uses a camera aimed at the new console and compares retained output with full redraw.

Press **C** or select **C CMR Backend** in Setup Menu to open the Compactified Metric Renderer. Use its Engine tab to choose K-001 through K-010. **C** returns to World Lab. The lower-right view selector offers Shaded, Depth, Wire, Contour, and Edges. Press **M** to click a view, **F10** to cycle forward, or **Shift+F10** to cycle backward. The alternative geometry engines add a Work heat map. [CMR controls and research](../CMR.md)

The red **4D** button opens the dedicated Hypergeometry Chamber. Press **H** for the same action. [DRE-HYPER controls](../HYPER.md)

## Live render comparisons

Select **HD-001 Adaptive Shading** or **FX-001 Roughness Shine** from the start menu. Both experiments run in the room you choose. The same controls are available when launching directly with `--room`. Press **F9** after a menu launch to open the selected experiment's key guide.

| Key | Cycles | What the room shows |
|---|---|---|
| **F5** | Full → Adaptive → Coarse | Full evaluates the texture per pixel. Adaptive shares a sample within eligible 2×2 blocks owned by one face. Coarse shares any complete block of textured pixels and can cross textured face boundaries. Coverage and depth stay at native resolution. |
| **F6** | Authored → Stone → Flat | Use the room's assigned materials, apply procedural stone to all non-emissive surfaces, or turn the texture off. Use **Stone** in rooms with mostly flat materials to exercise F5. |
| **F7** | Off → GGX → LUT → GGX Mul → Reflect → Satin → Band | Compare per-face highlight models. **Shift+F7** cycles backward. |
| **F8** | Live → Held | Hold the scripted tick so camera paths, movers and scripted lighting pose stay fixed. Free camera input remains available. |

**GGX** is the scalar control. **LUT** samples a shared GGX distribution table. **GGX Mul** keeps the same model and replaces the fifth-power Fresnel call with multiplies. **Reflect** uses a fixed-power reflection lobe for camera-dependent glints. **Satin** gives light-facing surfaces a broad accent without computing an eye vector. **Band** uses a soft-edged reflection band for a more graphic finish. The last three intentionally change the highlight style. Scene geometry, coverage and depth stay the same. Whole-frame speed and visual preference for these variants are open comparisons. Compare the look while walking as well as at a held tick, since a convincing static highlight can behave differently under motion.

The HUD shows the active settings, presented FPS, CPU render time and the number of shared texture blocks. Press **P** to compare Auto, serial, layered and row-band pipelines. **U** cycles 100%, 75% and 50% internal resolution at the same window size. **K** cycles decorative stone relief in the lab. **Y** enables exact frame reuse under unchanged render inputs. The HUD shows **Y REUSED** when the scene renderer skipped that frame. See the [pipeline comparison](LAB_PIPELINES.md) for behavior and measurements. The FPS average restarts when a comparison setting changes. Use the shaded view and a held tick to compare the same pose. [Microscope results](../NEXT.md#hd-001-and-fx-001-microscope-runs)

The live-shading regression fixture verifies unchanged reciprocal depth for the four new modes, distinct outputs for the three stylized modes, and color agreement between GGX Mul and scalar GGX in aligned and angled views. The angled check allows one 8-bit level per channel. It runs in `ctest -R '^chamber_scenarios_and_projection$' --output-on-failure` using the [menu validation builds](RESEARCH_CATEGORIES.md#menu-validation).

The X11 software window check launched both menu entries, cycled and wrapped F5–F7, checked that F6 changed the room image, and compared consecutive Chaos Chamber renders while F8 was held and after resuming. The renderer test checks that experimental shading preserves inverse depth and that the default control restores the original color.

```sh
ctest --test-dir build --output-on-failure -j 2
ctest --test-dir /tmp/dre-detail-debug --output-on-failure -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-detail-san \
  -R '^chamber_scenarios_and_projection$' --output-on-failure
```


## Room inhabitants

Press **F2** to toggle NPCs. Press **F3** to cycle **Low → Medium → High → Low**. NPCs start off at Medium detail. The HUD shows the active tier, actor count and NPC source triangles. Detail changes add model parts while keeping the cast and its routes consistent. Press **F8** to hold the NPC pose alongside the scene for FPS and CPU-time comparisons.

| Room | Inhabitants |
|---|---|
| World Lab | A technician and a hovering drone |
| Throne Room v1 and v2 | A crowned king, courtiers and guards |
| Crowded Street | Citizens on both sidewalks and rats by the curb |
| Applelight Forest and The Wilderness | Flapping birds and squirrels |
| The Labyrinth | Sentries and rats |
| The Neon District | Citizens, workers and rats |
| The Horizon | Hikers and birds along the overlook |
| The Chaos Chamber | Hovering drones |

The inhabitants follow deterministic routes tied to the scene tick. Model geometry is solid in appearance and passable when walking. The chamber test renders all nine casts at each detail tier and verifies a repeated pose at the same tick. The X11 software-window check covered Street detail cycling and pose hold, plus the Chaos Chamber drone toggle. The Release, headless Debug and targeted sanitizer checks use the CTest commands above.

## TC-01 · The Throne Room v2

The 18 × 30 × 10 unit hall has stone courses, a checkerboard floor, six pillars, overhead beams, a recessed entrance and an assembled throne on a stepped dais. Warm local fixtures light the aisle. The teal cube and the cool moving light follow the eight [Throne Room scenarios](README.md). The CPU reference evaluates flat lighting per face, with procedural stone albedo sampled in world space. The renderer supports no dynamic shadows.

Use `--room chamber` or the **Throne Room v1** menu entry for the frozen original fixture. Existing TC-001–008 snapshots, damage benchmarks and GFX-011 use that fixture.

## TC-02 · The Labyrinth v1

The standard labyrinth is a 16 × 16 grid with 4-unit cell spacing and a 3.5-unit ceiling. Choose 8, 16, 32 or 64 cells per side with `--maze-size`, 3–8 units of cell spacing with `--maze-spacing` and 3–6 units of height with `--maze-height`. Corridor width is cell spacing minus the wall thickness at straight sections, with narrower passages at the gate. `--seed` controls the branches, stone tints and rotor instances.

Generation reserves a long approach, side alcoves and a three-by-three central chamber, then carves the remaining cells by seeded randomized depth-first traversal. Two smaller side halls connect to the carved corridors. Each passage has a reciprocal edge. All cells are reachable with the gate open. The central chamber has pillars, blue fixtures and a stepped platform. The approach uses warm fixtures, a lifting gate and a right-angle opening into the chamber.

| Mode | Labyrinth workload |
|---|---|
| TC-001 | Fixed camera in the central chamber |
| TC-002 | Fixed approach camera with the gate open and six rotors turning behind side walls |
| TC-003 | Repeated corridor and chamber traversal, with fast turns and the gate held open |
| TC-004 | Fixed approach camera watching the gate open and close |
| TC-005 | Repeated traversal with rotating props |
| TC-006 | Gate cycle and rotating props from the fixed approach camera |
| TC-007 | Traversal, gate, rotors and moving illumination |
| TC-008 | Full dynamics with 0–4,096 seeded rotors selected by `--objects` |

The route and gate are sampled from integer ticks at 60 ticks per second. The gate cycles every 300 ticks in the fixed-camera gate workloads. In the traversal workloads the gate stays raised while the camera crosses it in either direction. Walking and rendering use the same gate translation.

## TC-03 through TC-06

| Room key | Environment | Workload |
|---|---|---|
| **9** | TC-03 The Wilderness | Rolling walkable terrain, a winding trail, dense stands of conifers and seeded undergrowth |
| **6** | TC-04 The Neon District | Early Neo-Quebec street, with dark industrial façades, pipe bridges and opposing cyan and magenta lights |
| **7** | TC-05 The Horizon | A walkable overlook and layered ridgelines across a 900 × 600 unit landscape |
| **8** | TC-06 The Chaos Chamber | Dense seeded fields of overlapping, rotating slats with bright surfaces and changing depth coverage |

Press **F4** to cycle **2× → 3× → 4× → 2×**. The overlay shows the current multiplier and source triangle count before culling or clipping. The Wilderness budgets foliage against Applelight Forest. The Neon District budgets façade geometry against Crowded Street. The Chaos Chamber budgets rotating geometry against the static Throne Room v2. Those three rooms round up to a complete prop. The Horizon uses a 5,400-triangle terrain baseline plus a fixed 24-triangle sky and increases distant sampling density while retaining its geographic extent and walkable overlook. **Tab** switches between free exploration and a scripted view.

```sh
./build/dre_chamber --room tc-03 --detail 3
./build/dre_chamber --room tc-04 --detail 2
./build/dre_chamber_bench --room tc-06 --detail 4 --size 640x480 --frames 120
```

The benchmark CSV records the detail multiplier, source triangle count and depth checksum. Use the same seed, detail and tick range when comparing Chaos Chamber runs.

Validation used the following commands. The SDL X11 check opened each room with keys **6–9**, then verified three F4 presses advanced through both higher settings and wrapped to the default.

```sh
ctest --test-dir build --output-on-failure -j 2
ctest --test-dir /tmp/dre-detail-debug --output-on-failure -j 2
env -u LD_PRELOAD ASAN_OPTIONS=detect_leaks=0 ctest --test-dir /tmp/dre-detail-san \
  -R '^chamber_scenarios_and_projection$' --output-on-failure
```

The latter two builds used `-DDRE_DISPLAY=OFF`. The sandbox requires leak detection to be disabled for the AddressSanitizer and UndefinedBehaviorSanitizer run.

## Reference and measurement

The **16 × 16 Labyrinth at 640 × 480** is the standard workload for the World Laboratory’s above-60-FPS target. Use seed 12345, default corridor dimensions, shaded view and TC-007. The headless acceptance run covers a full 1,820-tick route, including gate crossings, turns and the chamber reveal. The CPU render p95 target is **below 16.67 ms**. Confirm the interactive target separately using frame intervals that include simulation and SDL presentation. The existing 60-frame approach sample provides a comparable baseline for that segment of the route.

```sh
./build/dre_chamber_bench --room labyrinth --mode TC-007 --maze-size 16 \
  --seed 12345 --size 640x480 --warmup 10 --frames 1820
```

Both builders emit the existing logical `Scene` with analytic boxes, tiled or triangular surfaces, material properties and lights. Box, tile, surface and local light indices identify generated instances for a fixed fixture configuration and seed. Material properties include RGB, emissive state and procedural pattern. The Labyrinth additionally exposes row-major cell IDs and four passage bits per cell for future spatial experiments.

The shaded reference uses texture and lighting directly in its CPU color buffer. Depth and wireframe views are also available with `--view` or **V**. The SDL overlay and presentation are absent from headless captures and render timings. Existing regional studies still select the frozen chamber.

```sh
./build/dre_chamber_bench --room labyrinth --mode TC-003 --maze-size 32 \
  --size 640x480 --tick 120 --warmup 10 --frames 120
./build/dre_chamber_bench --room labyrinth --mode TC-001 --size 320x240 \
  --snapshot /tmp/labyrinth.ppm
python3 tools/compare_chamber.py docs/research/chamber/world/TC-02-v1-t000.ppm /tmp/labyrinth.ppm
```

The new-room CSV records fixture, scenario, seed, maze dimensions, scene geometry, render work, color and reciprocal-depth sequence checksums, and payload memory. `geometry_faces` counts source faces once. `faces_submitted` and `faces_after_clip` count total face submissions and survivors of backface and frustum rejection across measured frames. The reference submits the entire scene, including potentially occluded faces. `samples_tested` counts the sum of clipped triangle bounding-box areas for comparison with earlier runs. `samples_covered` counts samples inside those triangles, including overdraw. Final visible-set size would require a separate visibility oracle.

CTest byte-compares the 320 × 240 captures for [Throne Room v2 at tick 137](world/TC-01-v2-t137.ppm) and [Labyrinth v1 at tick 0](world/TC-02-v1-t000.ppm).

See the [M 520 baseline](WORLD_LAB_M520.md) for the reference-machine measurements and [GFX-012](../RASTER_SPANS.md) for the paired comparison of the original and optimized raster kernels.
