# 07 · For the Love of the Wheel

[Seven-game roadmap and handoff instructions](README.md) · Open-world driving, racing and exploration

**Status** — Phase 02 verified on DREMBG. [Build, controls, evidence and screenshot](07/README.md). Phase 03 is next. Title and core scope chosen by the user. County, numbers, assists and sequence are proposals.

## Player promise

**If it's got wheels, it's got potential.** Explore an open low-poly world, race, earn a living and build absurd machines that obey understandable mechanical rules. A player can deliver mail on a moped, recover a logging truck and race a tuned wagon on the same day. A career entirely outside racing must be viable.

The player's chosen title replaces Redline. Keep the open roads and festival energy of Forza Horizon, hands-on ownership of My Summer Car, terrain and hauling decisions of SnowRunner, and street culture and tuning of NFS Underground 2 as design references. Create original vehicles, geography, characters and events.

**Core loop** — Find work or a race → choose a vehicle → prepare it → choose a route → drive and manage consequences → earn, repair, customize or explore. A proposed start gives you a rusty $300 hatchback, a socket wrench and half a tank. A bad repair should create a story. Provide a way back to a working vehicle.

## Next action

Phase 03 starts with three adjacent road sectors generated from one seed. Generate them in both orders and compare shared boundary positions, tangents and terrain heights. Drive across each seam, then regenerate from the same seed and compare samples. Keep the flat cone lane as a control. Retain the follow view until Phase 04.

**First test** — Accelerate from rest, turn through cones, stop and reset. Replay identical tick inputs at different display rates. Compare position, speed and heading at checkpoints within declared tolerances. Capture frame times separately from physics errors.

**First playable county route** — Leave the Birch Falls garage, pick up three parcels, choose paved or muddy roads, deliver to three addresses, buy a meaningful upgrade and rerun the route or enter an optional timed sprint. A saved game preserves ownership, modifications, money and delivered stops. Reentering a trigger cannot pay twice. Use simple stand-ins to test this loop before expanding the map.

## World proposal • Saint Alder County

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
| 03–04 · Roads and cameras | Reproduce a road seed and switch cameras without changing the car pose. |
| 05–08 · Ownership | Cross sector boundaries, retrieve a saved vehicle and undo mechanical and cosmetic changes. |
| 09–11 · Work and racing | Clear a blocked junction, pay once for three parcels and verify an optional sprint replay. |
| 12–16 · Specialized driving | Reverse a trailer, recover a stuck vehicle and complete a weather diversion with repairs. |
| 17–20 · County and release | Reconcile a shortage and fleet job, persist a barn find and verify saves and worst routes. |

## Proposed 20-phase sequence

Each line gives a demonstration to record before marking it complete. Small test scenes can precede the full system.

- [x] 01 · Drivable low-poly car — replay the cone run and reset.
- [x] 02 · Suspension, traction and drivetrain — compare braking on pavement and gravel.
- [ ] 03 · Procedural roads and terrain — regenerate a seeded route with continuous seams.
- [ ] 04 · Chase and cockpit cameras — switch during a turn without moving the car.
- [ ] 05 · Open-world streaming — cross a boundary twice at speed and reverse unexpectedly.
- [ ] 06 · Garage and ownership — park, reload and retrieve the same car.
- [ ] 07 · Mechanical customization — measure a gear change and undo it.
- [ ] 08 · Visual customization — save and restore paint, panels and wheels.
- [ ] 09 · Traffic and drivers — negotiate a junction and clear a blocked lane.
- [ ] 10 · Mail and packages — complete the county route and verify single payment.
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
