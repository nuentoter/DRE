# 07 · For the Love of the Wheel

[Seven-game roadmap and handoff instructions](README.md) · Open-world driving, racing and exploration

**Status** — Concept atlas 01 recorded. No gameplay milestone verified. Title and core scope chosen by the user. County, numbers, assists and sequence are proposals.

## Player promise

**If it's got wheels, it's got potential.** Explore an open low-poly world, race, earn a living and build absurd machines that obey understandable mechanical rules. A player can deliver mail on a moped, recover a logging truck and race a tuned wagon on the same day. A career entirely outside racing must be viable.

The player's chosen title replaces Redline. Keep the open roads and festival energy of Forza Horizon, hands-on ownership of My Summer Car, terrain and hauling decisions of SnowRunner, and street culture and tuning of NFS Underground 2 as design references. Create original vehicles, geography, characters and events.

**Core loop** — Find work or a race → choose a vehicle → prepare it → choose a route → drive and manage consequences → earn, repair, customize or explore. A proposed start gives you a rusty $300 hatchback, a socket wrench and half a tank. A bad repair should create a story. Provide a way back to a working vehicle.

## Next action

Define phase 01 on a short flat test lane. Specify units, vehicle dimensions, throttle, brake, steering, reset, fixed simulation tick and a recorded input sequence. Check current DRE build targets before choosing an integration point. Keep the simplest follow view until phase 04.

**First test** — Accelerate from rest, turn through cones, stop and reset. Replay identical tick inputs at different display rates. Compare position, speed and heading at checkpoints within declared tolerances. Capture frame times separately from physics errors.

**First playable county route** — Leave the Birch Falls garage, pick up three parcels, choose paved or muddy roads, deliver to three addresses, buy a meaningful upgrade and rerun the route or enter an optional timed sprint. A saved game preserves ownership, modifications, money and delivered stops. Reentering a trigger cannot pay twice. Use simple stand-ins to test this loop before expanding the map.

## World proposal • Saint Alder County

Read the [county atlas and 12 regional briefs](07-atlas/README.md) before terrain or job design. [County map](07-atlas/county.svg) · [Road graph](07-atlas/roads.json) · [First delivery loop](07-atlas/01-birch-falls.md). Keep the 60 location IDs stable across revisions. The proposed 16 × 9.6 km footprint awaits driving tests.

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

## Proposed 20-phase sequence

Each line gives a demonstration to record before marking it complete. Small test scenes can precede the full system.

- [ ] 01 · Drivable low-poly car — replay the cone run and reset.
- [ ] 02 · Suspension, traction and drivetrain — compare braking on pavement and gravel.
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

**Open questions** — Final county scale, walking outside vehicles, hands-on repair controls and driving assists. Test handling before committing to world size. Keep racing and work equally rewarding.

**Shared DRE candidates** — Sector streaming, replay inputs, traffic scheduling, terrain sampling and vehicle constraints.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).

### 2026-12-19 · County atlas 01

- On main, based on d75dfed. Added games/07-atlas with 12 district briefs, county and district SVGs, generation sources and road data. The regional descriptions, job examples and terrain are proposals.
- Ran `cd games/07-atlas && python3 build.py` in the atlas staging directory. Verified identical regeneration, 17 matching gates, 60 places, 130 edges, connectivity without trails or event ice and XML parsing. Rendered all 13 sheets in Inkscape. Corrected terrain clipping and map labels.
- No engine changes or gameplay benchmarks. The first vehicle test remains phase 01. When handling works, drive 01A–B–C–D–E–A in a greybox and compare the C–D trail against C–E–D. Check that early passage through E cannot award a parcel. Measure before locking distances, elevations or lane widths.
