# 07 · For the Love of the Wheel

[Seven-game roadmap and handoff instructions](README.md) · Open-world driving, racing and exploration

**Status** — Saint Alder map, off-road grass driving and Phase 10 mail verified on DREMBG. [Build, controls, evidence and screenshot](07/README.md). Phase 11 is next. Title and core scope chosen by the user. County, numbers, assists and sequence are proposals.

## Player promise

**If it's got wheels, it's got potential.** Explore an open low-poly world, race, earn a living and build absurd machines that obey understandable mechanical rules. A player can deliver mail on a moped, recover a logging truck and race a tuned wagon on the same day. A career entirely outside racing must be viable.

The player's chosen title replaces Redline. Keep the open roads and festival energy of Forza Horizon, hands-on ownership of My Summer Car, terrain and hauling decisions of SnowRunner, and street culture and tuning of NFS Underground 2 as design references. Create original vehicles, geography, characters and events.

**Core loop** — Find work or a race → choose a vehicle → prepare it → choose a route → drive and manage consequences → earn, repair, customize or explore. A proposed start gives you a rusty $300 hatchback, a socket wrench and half a tank. A bad repair should create a story. Provide a way back to a working vehicle.

## Next action

Check off-road shortcuts when designing sprint checkpoints. Survey the first sprint route in Birch Falls for turn clearance, grade and sightlines before placing gates. Phase 11 begins with an optional timed sprint on the county road. Validate checkpoint order, reject skipped gates, record a finish time and replay a ghost against a second run. Confirm finish order and preserve delivery progress.

**First test** — Accelerate from rest, turn through cones, stop and reset. Replay identical tick inputs at different display rates. Compare position, speed and heading at checkpoints within declared tolerances. Capture frame times separately from physics errors.

**First playable county route** — Leave the Birch Falls garage, pick up three parcels, choose paved or muddy roads, deliver to three addresses, buy a meaningful upgrade and rerun the route or enter an optional timed sprint. A saved game preserves ownership, modifications, money and delivered stops. Reentering a trigger cannot pay twice. Use simple stand-ins to test this loop before expanding the map.

## World proposal • Saint Alder County

Read the [county atlas and 12 regional briefs](07-atlas/README.md) before terrain or job design. Keep all 60 IDs stable. The [first playable map](07/README.md#saint-alder-county--first-playable-map) uses the proposed scale.

Fictional northern Maine and Canadian border country, with compressed distances and exaggerated terrain. Preserve exploration by giving shortcuts costs in time, traction, fuel or risk.

| District | Purpose |
|---|---|
| Birch Falls | Starter garage, mail and local packages |
| Port Mercer | Container terminal, freight and industrial work |
| Blackpine Mountains | Logging, switchbacks and rally |
| Saint Alder City | Street rivals, tuning shops and night races |
| The Barrens | Swamps, mud and recovery |
| Old Mill District | Junkyards, factories and drifting |
| North Country | Farms, tractors and supply routes |
| Crown Highway | Long-haul trucking and fast runs |
| Devil's Quarry | Crawling, construction and heavy equipment |
| Moosehead Lake | Camping, winter crossings and ice races |
| The Borderlands | Remote supply runs and odd contracts |
| Rustwood | Barn finds and abandoned settlements |

Plan day and night, four seasons, rain, snow, fog, thunderstorms, closures, frozen lakes, wildlife crossings, gas stations, collectibles, trails, hidden garages and abandoned vehicles. A storm can create plow and recovery work while disrupting an ordinary route.

## Vehicle families

- Everyday hatchbacks, beaters, sedans, wagons and minivans. Sports cars, roadsters, coupes, supercars, classic muscle, V8 drag cars, imports, tuners and drift builds.
- Pickups, vans, flatbeds, lifted off-road trucks, crawlers, expedition rigs, 18-wheelers, tankers and logging trucks with articulated trailers.
- Mopeds, scooters, minibikes, cruisers, sport and touring motorcycles, dirt bikes, ATVs and dune buggies.
- Tractors, combines, farm trucks, forklifts, bulldozers and loaders. Buses, mail and garbage trucks, ambulances, fire engines and tow trucks.
- RVs, campers, golf carts, riding mowers, motorized shopping carts and homemade contraptions.

Start with one hatchback. Compare it with a pickup on the same route. Two-wheel balance and articulated trailers need their own tests. Keep vehicle definitions separate from owned instances with unique parts, cargo, wear and location.

## Garage and simulation

| Area | Intended depth |
|---|---|
| Powertrain | Swaps, individual engine parts, torque curves, RPM, turbo, supercharger, carburetor or injection, ECU, cooling, exhaust, nitrous, clutch, transmissions, gear ratios, differentials and drivetrain conversions |
| Chassis | Independent suspension travel, springs, damping, alignment, ride height, brakes, weight reduction, ballast and cargo center of mass |
| Contact | Tire size, compound, pressure, slip, grip and wear across asphalt, gravel, mud, sand, snow and ice. Track surface resistance and weather |
| Ownership | Fuel, temperature, battery, alternator, starting, mechanical failure, cosmetic damage, diagnosis and repair |
| Appearance | Individual panels, kits, paint, vinyl and decal editor, tint, underglow, lights, wheels, spoilers, rust, stickers, plates, interior, steering wheel, instruments and audio |
| Equipment | Winches, plows, hitches, auxiliary tanks, roof and cargo racks, spares, snorkels, off-road lights, camping gear, hydraulic lifts, tow booms and flatbed conversions |
| Hauling | Hitch limits, articulation, braking, load distribution, cargo damage, towing and traction aids |

Allow a V8 hatchback, six-wheel limousine or lowered semi when mounting and clearance rules allow it. Show why a part fails to fit. Test that fitting and removing a part restores prior values without stacking bonuses.

Proposed assists range from **Sunday Driver** (forgiving), **Enthusiast** (handling and maintenance), **Mechanic** (component detail) to **You Did This to Yourself** (breakdowns and expensive mistakes). Keep simulation rules explainable across presets.

## Ways to earn a living

- Deliver mail, timed parcels, pizza, remote supplies, fuel, timber and long-haul freight. Score punctuality, condition, completeness and fuel cost.
- Drive a taxi, scheduled bus, garbage truck or snowplow. Work farms and construction sites, test vehicles, perform stunts or earn sponsorships.
- Offer roadside fuel, tires and batteries. Tow stranded drivers, repair customer cars, dismantle wrecks, restore and flip vehicles. Eventually buy property and run a fleet.
- Connect demand. A logging site consumes fuel, a station orders a tanker, a garage orders parts and a storm strands a truck. Start with one chain. Represent each contract with an ID, requirements, pickup, stops, condition, deadline, payout and recovery rules. Check cancellation, interrupted saves and duplicate payment.

**Comedy board** — A wedding cake on a rally stage, a tow truck stuck rescuing another tow truck, loose pumpkins downhill, a postal van street race, an engine delivery for the car carrying it, a demolition limousine, a tractor in a pool, 800 pounds of potatoes in anything that moves, the county mower championship and an order for seventeen refrigerators. Let the world take every job seriously.

## Motorsport

Underground street races, urban circuits, drag strips, mountain passes, drifting, dirt rally, rallycross, endurance, ice, mud bogging, rock crawling, hill climbs, autocross, truck and motorcycle races, demolition derbies, time trials, mower races, delivery races and unlimited classes. Include point-to-point routes, rivals, traffic avoidance, drafting, championships and ghost replays. Version ghost data with vehicle setup, track and physics rules.

## DRE work and art direction

Angular silhouettes, flat or vertex shading, small authored textures, billboard plants, modular buildings, simple cockpits, distance fog, inexpensive reflections, sparse transparency and readable night lights. Keep the landscape distinctive even at 320×180.

Initial triangle budgets to test per asset — player 2,000–5,000, nearby traffic 500–1,500, distant traffic 50–200, building 200–800 or distant 12–100, tree 4–40, pedestrian sprite or 100–300, road segment 4–32. Measure total visible work and overdraw before treating these estimates as limits.

Partition roads into connected sectors with visibility data. Compare predicted prefetch to ordinary streaming at forks, sudden U-turns and high speed. Use bounded background loading, reusable geometry, distant impostors, adaptive detail and optional dynamic resolution. Preserve parked vehicles and cargo across eviction. Compare reduced distant traffic updates with a full simulation. Test DREM+ terrain or physics alternatives against the same inputs and error limits. Moving cameras invalidate Astra's fixed backdrop shortcut.

## Development map

**County driving** — Start with the cone lane, then connect the Birch Falls garage, parcel pickup, a paved fork, a muddy shortcut and three addresses.

**Proposed structure** — Input feeds a fixed-tick car. A camera reads the resulting pose. Later, a sector manager will own roads and parked vehicles, a garage will own parts and a contract ledger will persist deliveries and payments.

| Stage | Demonstration to advance |
|---|---|
| 01 · Cone lane ✓ | Replay the slalom, brake inside the marked zone and reset at multiple display cadences. |
| 02 · Handling ✓ | Compare braking surfaces, shift gears, settle the suspension and complete both slaloms. |
| 03 · Roads ✓ | Reproduce the three sectors in either order and drive across both seams. |
| 04 · Cameras ✓ | Switch cameras during a turn without changing the car pose. Orbit, look around and restore zoom. |
| 05 · Streaming ✓ | Turn at speed and revisit an evicted sector with matching road samples, frames and collision. |
| 06 · Ownership ✓ | Park BF-001, reload in another process and retrieve it once. |
| 07 · Gearing ✓ | Fit shorter gearing, compare rpm, undo and reload a saved build. |
| 08 · Appearance ✓ | Save and undo paint, panels and rims independently of gearing. |
| 09 · Traffic ✓ | Yield at a junction and resume after the van clears. |
| 10 · Mail ✓ | Deliver three parcels, resume after restart and pay once. |
| County layout ✓ | Connect all 60 destinations across 17 gates with the winter crossing closed. |
| Grass driving ✓ | Leave the road with each vehicle and rejoin pavement. |
| 11 · Racing | Validate sprint checkpoints, finish order and ghost playback. |
| 12–16 · Specialized driving | Reverse a trailer, recover a stuck vehicle and complete a weather diversion with repairs. |
| 17–20 · County and release | Reconcile a shortage and fleet job, persist a barn find and verify saves and worst routes. |

## Proposed 20-phase sequence

Each line gives a demonstration to record before marking it complete. Small test scenes can precede the full system.

- [x] 01 · Drivable low-poly car — replay the cone run and reset.
- [x] 02 · Suspension, traction and drivetrain — compare braking on pavement and gravel.
- [x] 03 · Procedural roads and terrain — regenerate a seeded route with continuous seams.
- [x] 04 · Chase and cockpit cameras — switch during a turn without moving the car.
- [x] 05 · Open-world streaming — cross a boundary twice at speed and reverse unexpectedly.
- [x] 06 · Garage and ownership — park, reload and retrieve the same car.
- [x] 07 · Mechanical customization — measure a gear change and undo it.
- [x] 08 · Visual customization — save and restore paint, panels and wheels.
- [x] 09 · Traffic and drivers — negotiate a junction and clear a blocked lane.
- [x] 10 · Mail and packages — complete the county route and verify single payment.
- [ ] 11 · Racing and rivals — validate checkpoints, finish order and ghost playback.
- [ ] 12 · Cargo and trailers — compare loaded braking, reversing and unhitching.
- [ ] 13 · Off-road and recovery — get stuck, anchor a winch and recover.
- [ ] 14 · Bikes and odd vehicles — finish a route on a moped, dirt bike and mower.
- [ ] 15 · Seasons and weather — close a road and reroute a contract.
- [ ] 16 · Mechanical damage — diagnose a failed start, repair and drive away.
- [ ] 17 · Regional economy — follow one fuel shortage through delivery and restock.
- [ ] 18 · Property and businesses — reconcile a fleet job against the ledger.
- [ ] 19 · Exploration — recover a barn find and revisit its emptied location.
- [ ] 20 · Release — profile worst routes, test saves, tune progression and document builds.

**Open questions** — County scale, walking outside vehicles, hands-on repair controls and driving assists. Test handling before committing to world size. Keep racing and work equally rewarding.

**Shared DRE candidates** — Sector streaming, replay inputs, traffic scheduling, terrain sampling and vehicle constraints.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).

### 2026-12-18 · Game 07 · Phase 01 verified locally

- Read [GitHub main at d75dfed](https://github.com/nuentoter/DRE/tree/d75dfed/games). Its latest session contained the design only. Worked on DREMBG at `b49df7d` with existing local changes preserved. Imported the game notes and added the seven development maps, `games/07/` and this entry. All changes are local and uncommitted. The branch-local Astra headers are also untracked. Include them when transferring this build.
- Chose a standalone CMake target after checking the DRE targets and verified Genesis roadmap. The prototype uses an original hatchback, a fixed 120 Hz simulation, four gates and a minimal follow view. These values are test choices. County scale and assist choices remain open.
- [WHEEL-001 commands and evidence](07/README.md#reproduce-the-checks) cover the Release build, dummy SDL software window, headless sanitizer build, deterministic replay and separate render samples. Passed all four gates, stopped at Z 65.5859 m and reset. Synthetic frame schedules matched the direct control exactly. LeakSanitizer required a rerun outside the sandbox. No manual driving or real display timing verified.
- Next, run the matched Phase 02 braking fixture above. Retain the existing cone tape as the regression control.

### 2026-12-18 · Game 07 · Phase 02 verified

- DREMBG began at `b49df7d` without a remote counterpart. GitHub main remained at `d75dfed`. Commit `4b4c7b1` preserved the seven expanded notes, the Phase 01 local build and its two required Astra headers. This follow-up updates the game, tests, handoff and synchronization instructions. Unrelated Atlas and research work stays local.
- [WHEEL-002](07/README.md#wheel-002--surface-and-handling-checks) adds surface grip, automatic gearing, sprung pitch and roll, a brake trial and a slalom demonstration. Pavement stopped in 9.55 m and gravel in 15.9053 m. Both demonstrations cleared all gates. The old input tape still ends at its original stopping coordinates.
- Release and SDL dummy presentation passed. Headless Debug passed with address, leak and undefined-behavior checks. An initial render checksum changed when the reset frame picked up the new HUD. Keeping the reference mode through reset isolates the original fixture. See the linked runbook for commands and limitations.
- Next, prove order-independent sector generation with matching seams. Physical vehicle calibration, uneven ground, full display timing and manual driving remain open.

### 2026-12-18 · Game 07 · Phase 03 verified

- Local DREMBG and GitHub DREMBG started at `48aa8a0`. Main was still at the design handoff `d75dfed`. Updated `games/07/`, this note and the [index](README.md). Other local research changes remain separate.
- Added a seeded road generator, terrain renderer, repeatable tour, manual driving and sector tests. Chose 128 m sectors and seed 7 as fixture defaults. The cone lane is still available with **L**.
- [WHEEL-003](07/README.md#wheel-003--road-continuity) records commands, tolerances, route counts and limitations. Release CTest passed all three tests including dummy SDL. Headless Debug passed both tests with ASan, LeakSanitizer and UBSan outside the ptrace sandbox. The preview at seed 7 was inspected. Manual driving on a physical display remains untested.
- The sample geometry is repeatable. Hills do not yet change drivetrain load. No streaming or frame-rate claim. Next, verify the Phase 04 camera switch against an unchanged input sequence.

### 2026-12-18 · Game 07 · Phase 04 verified

- DREMBG began at `7ec0c77` locally and on GitHub. GitHub main remained at `d75dfed`. Changes cover `games/07/`, the [index](README.md) and this note. Unrelated local research edits remain outside the game commit.
- **C** toggles the chase and driver’s-seat views without resetting the car or input tape. The cabin has a steering wheel, speedometer, tachometer, gear display, progress lamps and a view over the bonnet. The first render obscured parts of the gauges and road. Adjusted the steering rim and pillar widths after inspecting the preview.
- [WHEEL-004 commands and checks](07/README.md#wheel-004--camera-independence) cover the seed 7 turn, crest and near-cone cases. Release passed four tests including SDL dummy presentation. Headless Debug passed three with address, leak and undefined-behavior sanitizers outside the ptrace sandbox. The Phase 01 control checksum remained 24609255. Physical keyboard and display testing remains open.
- Next, verify Phase 05 sector eviction and reentry against the fully resident control. The current road still keeps all three sectors in memory.

### 2026-12-18 · Game 07 · Phase 04 mouse controls

- Local and GitHub DREMBG started at `e0d9035`. Main was at `d75dfed`. Updated the renderer, SDL input, camera tests, previews and [controls](07/README.md) under `games/07/`. Unrelated working files remain separate.
- Mouse movement orbits the car or turns the driver’s head. The wheel controls chase distance or cockpit field of view independently. Middle-click restores the current view. Tab toggles capture. Added geometry for the newly visible vehicle sides, front and cabin.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames` and the [headless sanitizer commands](07/README.md#reproduce-the-checks). All four Release tests and three sanitizer tests passed. Inspected seed 7 side and front views. The additional body detail initially changed the classic control checksum. Preserving its original mesh at the default view restored 24609255.
- SDL events were simulated. Physical input and camera collision with scenery remain untested. The next development milestone remains Phase 05 sector eviction and reentry.

### 2026-12-18 · Game 07 · Phase 05 verified

- Local and GitHub DREMBG started at `9fd2015`. Main remained at `d75dfed`. Kept unrelated working files separate.
- Replaced the solid rectangle beneath the car with soft ground shading. Inspected the [shoulder preview](07/shoulder.png). Extended the county to 64 sectors with four live slots and a U turnaround shortcut.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, the [headless sanitizer checks](07/README.md#reproduce-the-checks) and [WHEEL-005](07/README.md#wheel-005--sector-reentry). All five Release and four sanitizer tests passed. Ten crossings and the turnaround matched the resident control.
- SDL used the dummy display. Manual driving and loading latency remain untested. Next, verify garage ownership across a restart.

### 2026-12-19 · Game 07 · Phase 06 and steering verified

- Local and GitHub DREMBG started at `861365e`. Main remained at `d75dfed`. Changes under `games/07` and game notes only. Unrelated edits remain local.
- Added gradual steering, speed-dependent lock, self-centring, angled front wheels and cockpit steering feedback. The previous slalom timing clipped a cone. Earlier steering triggers restored clean runs on both surfaces. Added Birch Falls parking, saving and single retrieval for BF-001.
- On the WHEEL-001 host ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames`, the [garage preview](07/README.md#wheel-006--steering-and-birch-falls) and [headless sanitizer checks](07/README.md#reproduce-the-checks). Six Release and five sanitizer tests passed, including a two-process restart and 400 short county drives. The classic checksum stayed 1174464876.
- SDL used the dummy driver. Physical keyboard feel, simultaneous game instances and power loss during a save remain untested. Only parked state persists. Next, fit a different final drive, verify rpm at fixed speed and gear, then undo the change.

### 2026-12-19 · Game 07 · Phase 07, Hill demake and reverse

- Local and live DREMBG started at `6501ca7`. Main remained at `d75dfed`. Updated Game 07 and the games index. Left unrelated local work separate.
- [Hill demake review](07/HILL_PORT.md) records the native models, five off-road tunes, adapted drivetrain and suspension, original replacement bodies and future reuse candidates. A fresh Down or S press checks four wheel speeds independently of chassis motion. The original brake press stays a brake.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames`, the [fleet preview and checks](07/README.md#wheel-007--vehicles-and-reverse) and [headless sanitizer suite](07/README.md#reproduce-the-checks) on the WHEEL-001 host. Seven Release and six sanitizer tests passed. Inspected all six rendered vehicles. Classic checksum remained 1174464876.
- SDL used the dummy display. Manual pedal timing and independent terrain contact remain unverified. The donor's recovered commercial meshes were excluded. Next, round-trip a cosmetic change through the garage without altering mechanical state.

### 2026-12-19 · Game 07 · Control guide and FPS

- Local and GitHub DREMBG started at `4f6b778`, main at `d75dfed`. Added a top control guide using Chamber’s bitmap font in `games/07/hud.hpp`. F1 hides the guide while retaining completed SDL frames per second. Unrelated work remains local.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `(cd build/wheel && ./dre_wheel --hud-preview)` and the [headless sanitizer checks](07/README.md#reproduce-the-checks). Eight Release and seven sanitizer tests passed. Both views preserved depth and pixels below the guide. Inspected the [preview](07/hud.png) with a simulated 50 FPS input.
- SDL used the dummy driver. Physical monitor refresh was unmeasured. Phase 08 remains next with a garage appearance round-trip.

### 2026-12-19 · Game 07 · Phase 08 verified

- Local and GitHub DREMBG started at `8aeaa2b`. Main remained at `d75dfed`. Updated the garage, fleet, renderer, HUD, tests and notes. Unrelated work remains local.
- All six models support paint, panels, rim finishes and a stock appearance reset. The WHEEL3 garage record preserves mechanical and cosmetic settings. Both older formats remain readable.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames`, the [appearance previews](07/README.md#wheel-008--birch-falls-appearance), HUD preview and [sanitizer checks](07/README.md#reproduce-the-checks). Nine Release and eight sanitizer tests passed. Inspected the six builds and bay guide. Classic checksum stayed 1174464876.
- SDL used the dummy display. Physical input remains untested. Vehicle switching still starts stock and only one parked build persists. Next, verify junction traffic and blocked lane recovery.

### 2026-12-19 · Game 07 · County collision repair

- Started at matching local and GitHub DREMBG `db0938e` with main at `d75dfed`. Updated Game 07 geometry, handling, tests and notes. Other local edits remain separate.
- Replaced the 6.5 m failure threshold with [rotated vehicle footprints and recoverable county stops](07/README.md#county-collisions). Checked all six models forward and backward, workshop clearance, shoulder gaps, blocked turnarounds, sector reentry and cone contact.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames` and the [headless sanitizer suite](07/README.md#reproduce-the-checks). The old reentry fixture started inside a marker and expected failure. Replaced it with a legal approach and a 1 mm stopping tolerance on both roads. All ten Release and nine sanitizer tests then passed. Classic checksum remained 1174464876.
- The response stops the car on planar contact. Damage, glancing slides and manual input feel remain untested. Phase 09 still begins with junction traffic and blocked lane recovery.

### 2026-12-19 · Game 07 · Drive-in workshop and Phase 09 verified

- Local and GitHub DREMBG started at `71b94f0`, main at `d75dfed`. Updated Game 07 and the game index. Unrelated local edits remain separate.
- Removed the door marker from both rendering and collision. Added workshop walls, a rising shutter, automatic entry, a live vehicle screen and road exit. Added a crossing van, approach checks, a temporary blockage and tour recovery at 96 m. Fixed terrain gaps and adjusted the preview framing after inspection.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, the [workshop and junction previews](07/README.md#wheel-009--crossing-traffic) and [headless sanitizer commands](07/README.md#reproduce-the-checks). Twelve Release and eleven sanitizer tests passed. All six vehicles entered and exited. Twelve seeds cleared the blocked lane.
- Ran `timeout 25 xvfb-run -a bash /tmp/wheel-drivein-smoke.sh` with temporary XDG data and xdotool. Held W, selected V, 1, J and E, quit and relaunched, then used E and Enter. Verified the parked Alder Wagon and its short gears survived and retrieval removed the record. The local smoke script is outside the repository.
- Only the main road is player-drivable at the crossing. Traffic uses one local driver. Next, verify a three-stop parcel route and one payment.

### 2026-12-19 · Game 07 · Phase 10 verified

- Local and GitHub DREMBG started at `8334e68`, main at `d75dfed`. Updated Game 07 and the index. Unrelated work remains local.
- [Birch Falls mail](07/README.md#wheel-010--birch-falls-mail) offers a single $150 route with three ordered addresses and an independent progress record. Loading, stopping, handoff, tour braking and completion are playable. Payout derives from the third delivery. No spending or repeat jobs yet.
- Ran `cmake --build build/wheel`, `ctest --test-dir build/wheel --output-on-failure`, `build/wheel/dre_wheel --frames`, `(cd build/wheel && ./dre_wheel --mail-preview && ./dre_wheel --workshop-preview)` and the [headless sanitizer build](07/README.md#reproduce-the-checks). All 13 Release tests passed. Two combined sanitizer runs terminated with status 143. All 12 passed using the same sanitizer CTest command separately with `-R '^mail_route$'`, `-R '^road_seams$'` and `-E 'mail_route|road_seams'`. Classic checksum stayed 1174464876.
- Initial fleet coverage found hill-start rollback in 52 of 144 automated runs. Holding the brakes during axle take-up fixed the full matrix of six vehicles, twelve seeds and two surfaces. Ran `timeout 150 xvfb-run -a bash /tmp/wheel-mail-smoke.sh` with temporary XDG data and simulated W, M, Enter, T and E. The ledger advanced through all three stops and remained complete after restarting and pressing M. The smoke script stays local.
- Next, verify sprint gates, finish order and a replay ghost without affecting mail progress.

### 2026-12-19 · First playable Saint Alder County

- GitHub and local DREMBG began at `e2184ca`. Imported the atlas directory from main `7624678`. Preserved unrelated changes. Updated Game 07 and the index.
- Baked 130 links into 225 segments. Added manual driving, district scenery, a map, navigation, guided routes, fast travel and the ordered Birch Falls job. K retains the seeded test road. See [controls and limits](07/README.md).
- Ran `python3 games/07/import_atlas.py` twice with identical output. An early Release build ended with status 143. Rebuilt with `cmake --build build/wheel`, ran `(cd build/wheel && ./dre_wheel --atlas-preview && ctest --output-on-failure)` and `build/wheel/dre_wheel --frames`. All 14 tests passed. Classic checksum 1174464876. All 13 [Debug headless sanitizer tests](07/README.md#reproduce-the-checks) passed.
- Inspected twelve hub views, corrected negative grid coordinates and separated overlapping surface depths. Ran `timeout 30 xvfb-run -a bash /tmp/wheel-map-smoke.sh` with temporary XDG data. Used F2, Right, F to reach Port Mercer, then F2, Right, Enter, T and R to return to Birch Falls. The xdotool script stays local.
- Routing checks cover all 4,620 origin and destination pairs. Manual driving has not been surveyed end to end. Next, check turns and elevation on a candidate Birch Falls sprint before Phase 11.

### 2026-12-19 · Grass driving

- Local and GitHub DREMBG began at `8a8b91f`, main at `7624678`. Removed the invisible shoulder stop on the atlas. Added grass grip and drag, a HUD indicator and a return line to the nearest open road. Dry ground shares one grass model. Scenery remains decorative.
- Ran `cmake --build build/wheel && ctest --test-dir build/wheel --output-on-failure` and the [Debug headless sanitizer commands](07/README.md#reproduce-the-checks). A Release build exited 143 and passed on retry. A standalone ASan check required clearing LD_PRELOAD. All 14 Release and 13 sanitizer tests passed.
- The atlas fixture drives all six vehicles 50 m out and back, approaches pavement from a field and checks water and county limits. Next, account for shortcuts in sprint gates.
