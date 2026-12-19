# For the Love of the Wheel · Phase 10

[Design, milestone map and session log](../07-for-the-love-of-the-wheel.md)

## Saint Alder County · first playable map

The [atlas](../07-atlas/README.md) is the default world. Drive from Birch Falls across 12 districts, with 60 destinations and 17 shared gates across 16 × 9.6 km. W accelerates, S brakes or reverses and A/D steer. Follow the mint route on the minimap. The first destination is the post office.

![County route to Port Mercer](atlas.png)

- **F2** pauses driving. Click a place or use left/right for districts and up/down for destinations. **Enter** plots a route, **F** jumps there and **Esc** cancels.
- **T** follows the route in a guided preview. Steering or driving takes back control. **R** returns to the garage approach. **K** switches between the atlas and the original seeded test road.
- For mail, stop within 18 m of **01B Post Office** and press **M**. Stop and press **E** at **01C Schoolhouse**, **01D Maple Dairy** and **01E Falls Store**, in order. Each handoff selects the next destination. Press **T** again for each leg. Both worlds share the same single payment and delivery record. Fast travel is available during jobs.

![Leaving Birch Falls on the post office route](atlas-drive.png)

The first layout uses level roads, sharp bends and illustrative scenery. Drive across dry ground to take a shortcut. **GRASS** indicates lower grip and more rolling resistance. A gold line points to the nearest open road, and the mint route continues from there. The guide follows mapped junctions. The winter ice link is closed. The tour follows the line directly and can change heading instantly. Water tiles away from roads, the county perimeter and the workshop constrain manual driving. Scenery is decorative. Elevations, engineered crossings, per-site buildings and county traffic remain future work.

Run `python3 games/07/import_atlas.py` after editing the [road graph](../07-atlas/roads.json). The checked-in header lets the game build without Python. From the repository root run `(cd build/wheel && ./dre_wheel --atlas-preview)` for the chart, garage approach, driving view and twelve regional views. The county_atlas test checks routing from every shared node to every destination, map picking, rendered depth, workshop entry, guided travel and ordered mail.

**Hold W or Up to enter Birch Falls Garage.** A fresh start faces the workshop. The shutter lifts as you approach and the garage screen opens when you drive in. Press **Enter** to leave facing down the county road. **R** resets the county car facing the garage. **T** starts the automated tour.

![Open workshop and clear approach](approach.png)

![Birch Falls vehicle screen](workshop.png)

Orbit with the mouse, zoom with the wheel and middle-click to reset the view. **V** cycles stock vehicles, **1–3** change appearance, **0** restores the factory look and **J** changes gearing. The five trail vehicles also offer **H**, **F** and **X** for range, drive and axle locks.

**E** parks and saves the current vehicle. Quit with **Esc** to keep it parked. When parked, press **E** to retrieve it before editing or leaving. Entering the garage alone does not save. Retrieval consumes the single parking record.

**On the K test road only, press M in the garage to take the mail route.** Press Enter and drive yourself, or press T after leaving to start an automated run. Brake to a stop inside each marked delivery zone, then press E to hand over a parcel. The tour driver waits for E at each address.

**F1** toggles the top control guide in both views. The FPS counter stays visible and updates every half-second using completed SDL window updates. Garage and drivetrain hints appear when available. MMB means middle mouse button.

![Control guide in the garage bay](hud.png)

The preview uses a simulated 50 FPS cadence for layout testing. Recreate it with `(cd build/wheel && ./dre_wheel --hud-preview)`.

![Driver’s view on the seed 7 county road](cockpit.png)

**Press C to switch between chase and cockpit views.** Try **T** for the automated drive, then switch views during a bend. The camera stays selected when restarting, changing roads or loading the cone course.

Move the mouse to orbit the car in chase view or turn your head in the cockpit. Scroll up to move closer or narrow the cockpit field of view. Scroll down to pull back or widen the view. Each camera remembers its own settings.

- **Middle-click** restores the active view’s direction and zoom.
- **Tab** releases the pointer or enables mouse look again.

![Chase orbit and cockpit side view](mouse-look.png)

![Chase view at the same position](county.png)

From the DRE root on this working branch, build the standalone target with the local `astra/art.hpp` and `astra/solids.hpp` headers available.

```sh
cmake -S games/07 -B build/wheel -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/wheel
ctest --test-dir build/wheel --output-on-failure
./build/wheel/dre_wheel
```

## Original test road (K)

Press K while driving to load an 8,192 m county route with 64 sectors. **W / Up** accelerates, **S / Down** brakes or selects reverse and **A/D** steer. Stay within the shoulders. The lights repeat the overhead markers in groups of three. The window title shows overall progress. **U** instantly turns the car around at its current speed, including during a tour, if the new pose is clear. **T** starts an automated drive and **R** restarts for manual driving. **N** starts the next seed. To revisit a route, run `./build/wheel/dre_wheel --seed 7` with the number shown in the window title. **L** switches between the road and the cone lane.

**G** switches between pavement and gravel and starts a fresh run. **B** runs an automatic braking trial from 12 m/s on the selected surface. The title displays distance in centimetres. On the cone lane **T** demonstrates the slalom. Aim for about 19 km/h in the slalom. In chase view the lower HUD row shows gear and engine speed. In the cockpit the left dial spans 0–100 km/h, the right spans 0–6,500 rpm and the green number shows the gear. The original P replay uses fixed first gear and idle rpm because its control model has no drivetrain.

![Gravel demonstration](gravel.png)

![Hatchback approaching the first cone gate](cone-run.png)

**P** plays the Phase 01 reference drive. **Esc** quits. Line up with each pair of cones in order. Stop in the green zone after the checkered line. The top left shows gate progress and speed. A red strip marks failure and green marks success. The car cannot reverse in this fixture.

## WHEEL-010 · Birch Falls mail

![Approaching Pine Lodge with the delivery guide](mail.png)

| Stop | County distance |
|---|---|
| Pine Lodge | 160 m |
| Mill Depot | 320 m |
| Ridge Farm | 544 m |

Follow the lower HUD and look for the envelope sign on the right. Stop within six metres of the target along the road. If you overshoot, use U to turn around or reverse. The illustrated FPS field is blank until the first timed window in live play.

The first contract pays **$150 once** after the third stop. The one-time award is derived from the completed route. There is no shop or spending system yet. The route belongs to the player across seeds and vehicles. Pickup and each handoff replace `bf-mail-01.sav` in SDL’s DRE/Wheel directory. Parking and retrieving the car leave that record untouched. Restarting restores the next address, without saving the car’s in-flight position.

Run `build/wheel/dre_wheel --mail` to drive the six stock vehicles on pavement and gravel across seeds 0–11. The route fixture checks ordered delivery, stopped handoffs and payment timing. The garage restart test resumes after the first stop in a second process, completes the route, revisits addresses and reloads a parked vehicle. Recreate the screenshot with `(cd build/wheel && ./dre_wheel --mail-preview)`.

## WHEEL-009 · Crossing traffic

![The tour waiting for a delivery van at the junction](junction.png)

At 96 m the main road crosses a delivery route. The side driver checks approaching traffic before entering. The first crossing includes a three-second stall with an amber beacon. During a tour the car brakes for the obstruction and resumes when the van clears. In manual mode brake or wait with **Space**. The van has collision checks in both directions. The side road serves the crossing driver only. This first demonstration uses one local van and resets when the player leaves the area.

```sh
(cd build/wheel && ./dre_wheel --workshop-preview && ./dre_wheel --traffic-preview)
```

The workshop fixture drives all six models through the shutter and checks stopping, fit, departure and closure. The junction fixture checks twelve seeds for a stop before the van, clearance without overlap, resumed driving beyond 130 m and yielding when the main road is occupied. The earlier road-generation fixtures keep traffic disabled.

## County collisions

Hitting a marker, gantry post, workshop, bollard or the outside of a shoulder stops the car. Release the accelerator and press **Down** to back away from a front impact. Use **Up** after a rear impact. Touching a cone still fails the slalom and **R** restarts it.

The vehicle footprint rotates with the chassis and uses separate front and rear dimensions. Road edges follow the rendered 2 m strips out to 7 m on either side. The county checks the proposed pose at 120 Hz, then bisects a blocked step ten times to retain the last clear pose. This is a planar stop response. It does not simulate damage, sliding along walls or continuous contact between ticks.

Run `build/wheel/dre_wheel --collisions` to check impacts, escape, overhangs and clearance, and `build/wheel/dre_wheel --stream` for marker contact after reentry.

## WHEEL-008 · Birch Falls appearance

![Customized builds of all six vehicles](finish.png)

Drive into the workshop in manual county mode. Retrieve a parked vehicle with **E** first. Orbit the chase camera to see the side and hood.

| Key | Action |
|---|---|
| 1 | Cycle factory paint, teal, amber, burgundy, blue, ivory and charcoal |
| 2 | Cycle stock panels, cream stripes and dark hood with side cladding |
| 3 | Cycle factory, bronze and silver rims |
| 0 | Restore factory appearance while keeping the current mechanical setup |
| E | Park and save the current build |

Changing vehicles with **V** starts a stock build. The single garage slot saves the selected appearance in WHEEL3 format. WHEEL1 and WHEEL2 records load with factory finishes.

Run `build/wheel/dre_wheel --finish` for the six-model check or `(cd build/wheel && ./dre_wheel --finish-preview)` to write six PPM files. Each control must change the side view and reset to identical pixels. After 600 matching input ticks, resetting appearance must leave identical car state. The separate garage test reloads a modified pickup and rejects an invalid paint index.

## WHEEL-007 · Vehicles and reverse

![Hatchback, Alder Wagon, Falls Utility, Boreal Long, Timber Pickup and Mesa Scout](fleet.png)

**S or Down** selects reverse immediately at rest. While rolling forward, brake until the wheels stop, release and press again. The title shows **WHEELS STOPPED** during a locked slide. Reverse can engage while the body still travels forward. Holding the original brake press keeps braking. **Space** always brakes. **W or Up** brakes backward motion and then drives forward. The red chase indicator shows reverse.

| Control | When stopped in county mode |
|---|---|
| V | Cycle vehicles on the garage screen. Each selection starts stock. |
| J | Fit or remove shorter gearing in the garage. |
| H | Switch high and low range on off-road vehicles. |
| F | Switch rear and four-wheel drive on off-road vehicles. |
| X | Toggle axle locks on off-road vehicles. |
| E | Park the selected vehicle in the garage or retrieve it. |

Retrieve a parked car before changing its setup. The garage stores one build. See the [Hill demake review](HILL_PORT.md) for model origins, solver limits and other reusable systems.

```sh
build/wheel/dre_wheel --fleet
(cd build/wheel && ./dre_wheel --fleet-preview)
```

The first command checks all six builds. The second also generates six PPM views. At 5 m/s in first gear, the hatchback's calculated shaft speed goes from 2,316.5 to 2,826.1 rpm and back. All six builds must reproduce the 1.22 ratio within 1e-8 rpm and recover the original exactly. Other checks cover forward wheel motion, brake hold, reverse during a slide, reverse yaw, forward recovery, split axle capacity and grade response. The garage restart test now uses a modified pickup and checks a legacy hatchback save.

## WHEEL-006 · Steering and Birch Falls

The original outdoor parking controls have moved inside the workshop. Legacy outdoor parking records still load at their saved position. Press **E** to retrieve the car, then **R** to line up with the workshop.

The workshop has one save slot for the selected vehicle. Parking writes a temporary file and renames it to `birch-falls.sav` under SDL’s DRE/Wheel preferences directory. It records vehicle ID, seed, surface, position and heading. Transient suspension, steering and drivetrain state reset. Retrieval consumes the record. Driving away without parking again leaves no saved trip. Run one game instance at a time.

The live car now takes 0.25 s to reach lock at constant speed and about 0.17 s to centre. The virtual front wheel reaches 30.9° at rest and 2.7° at 72 km/h. The two front wheels follow different arcs using Ackermann geometry with a 2.45 m wheelbase and 1.48 m track. The cockpit uses a 15:1 ratio. These are keyboard tuning choices. Grip still limits yaw, and the P reference tape retains its original steering.

```sh
ctest --test-dir build/wheel --output-on-failure
(cd build/wheel && ./dre_wheel --garage --seed 7)
```

The garage test runs separate park and retrieve processes in a temporary directory. A seed 42 gravel pickup must replace the fresh seed 7 state exactly, drive after retrieval and reject duplicate retrieval. Moving and out-of-bay attempts must fail. Steering checks cover gradual input, stationary lock, inner and outer angles, speed limits and centring. The two slalom demonstrations use earlier turn points to accommodate rack travel.

## WHEEL-005 · Sector reentry

![Soft contact shading over the road edge](shoulder.png)

The old shadow box covered road paint and projected beyond the tyres. The chase camera now uses existing depth to locate ground pixels beneath the car and darkens them with a soft elliptical falloff. This approximation follows the local grade and leaves depth intact. The classic render checksum changed from 24609255 to 1174464876 with the new shading.

```sh
build/wheel/dre_wheel --stream
(cd build/wheel && ./dre_wheel --shoulder --seed 7)
build/wheel/dre_wheel --frames
```

The test checks whether deterministic generation in four reusable slots reproduces a fully resident 64-sector road. Both use the same generator. Seed 7 drives past 700 m, turns immediately and returns to the start. Every tick matches the resident vehicle state. Five seams in each direction were crossed above 12 m/s. Colour and depth matched at all ten crossings and the turnaround, with no missing geometry relative to the control. Redrawing each pose caused no reloads. The regenerated first sector and a marker impact also matched.

On the WHEEL-001 host and Release configuration, the cache peaked at four slots (20,832 bytes of slot storage), with ten loads and six evictions. This is a correctness check of synchronous generation on one route. It cannot detect defects shared with the control. Loading latency and prefetch remain unmeasured.

## WHEEL-004 · Camera independence

The camera belongs to the viewer. The simulation records the steering command for the wheel animation. The cockpit eye sits 1.22 m above the road, 29 cm left of centre and 6 cm behind the vehicle origin. Both views track the road grade. The cabin geometry uses Astra’s existing CPU depth buffer and near-plane clipping.

```sh
build/wheel/dre_wheel --cameras
(cd build/wheel && ./dre_wheel --cockpit --seed 7)
(cd build/wheel && ./dre_wheel --county --seed 7)
```

Each preview command writes `wheel.ppm` at the same marker. Save the first file before taking the second.

Hypothesis — Camera selection should leave the entire fixed-tick state unchanged. For the seed 7 control, record pilot inputs, then replay them with and without switches. Compare all car fields after every tick. Switch at steering samples and crests, and keep the cockpit selected from 100 to 150 m across the first sector boundary. On returning immediately to chase at a sampled pose, compare the full colour and depth buffers exactly.

On the WHEEL-001 host, all 3,795 ticks matched, including three steering samples and two crests. Six additional frames around the first slalom gate exercised nearby geometry. Sampled cockpit depths stayed finite and above 0.0399 m. The lower central windscreen patch showed depths of 3–20 m. Returned chase frames matched exactly. This checks the sampled poses on the same build. It does not establish visibility on every seed or measure display latency.

### Mouse look and wheel zoom

The chase camera can orbit all the way around the car. The cockpit eye stays at the driver’s seat, with about 85 degrees of yaw available to each side. Wheel input is bounded to six steps either side of the default, including fractional steps on supported SDL versions. The camera does not collide with scenery, so nearby objects can obscure the car.

The `--cameras` check exercises both zoom directions, horizontal and vertical limits, finite depth and exact reset of colour and depth on the seed 7 route. The SDL dummy test injects motion and wheel events. Physical mouse feel remains untested.

## WHEEL-003 · Road continuity

The route spans 384 m along the forward axis. Three 128 m sectors each hold 65 cross sections spaced 2 m apart. In `road.hpp`, a seed, global position and channel identify each control point. Cubic Hermite interpolation with centred slopes gives the road its bends and elevation. Both owners of a boundary compute the same row independently. The road edge check and `landscape.hpp` use the same centre samples. Roadside hills, trees, markers and gantries use the same global coordinates.

Hypothesis — Independent generation can reproduce a continuous road in either sector order. The forward-order control and reverse-order candidate use conventional seeded sampling. The test compares every row exactly, including shared positions, derivatives and six terrain heights. It also checks the spline derivative against a centred difference within 0.03 lateral and 0.01 vertical slope. The automated driver steers toward a 12 m lookahead and requests throttle below 13 m/s. Crossing a seam must advance exactly one sector with displacement below 0.2 m and height change below 0.04 m per tick.

```sh
build/wheel/dre_wheel --roads
(cd build/wheel && ./dre_wheel --county --seed 7)
```

On the WHEEL-001 host, seeds 0–199 passed both orders. All 400 pavement and gravel drives reached the finish, crossing 800 internal boundaries. At seed 7 the two regenerated views at each marker were pixel-identical on each surface. The default preview matched explicit seed 7 byte for byte and differed from seed 12. A negative seed was rejected. The original cone checksum remained 24609255. These are correctness checks only.

In the WHEEL-003 control all sectors stay resident. The road mesh uses straight spans between samples. Elevation affects the follow view, while vehicle speed and grip still use planar physics. The route ends at the third marker. Gravity on grades and independent tire contact remain future work.

## WHEEL-002 · Surface and handling checks

The live car uses a 1,080 kg test mass, 0.30 m tire radius, three forward ratios and a 4.1 final drive. It upshifts above 4,900 rpm and downshifts below 2,200 rpm. Engine torque varies with speed. Brake input takes priority. Steering uses the remaining acceleration budget after longitudinal grip. Two damped springs rotate the body around the axles while the wheels stay on the flat surface. These are proposed game values. There is no independent wheel travel, clutch slip or uneven-ground tire physics yet.

Hypothesis — Lower available grip increases stopping distance with identical brake input. Both runs start at 12 m/s and use 120 Hz ticks with brakes held. The conventional friction circle and spring model are a baseline. Requested deceleration is 7.5 m/s², capped at the surface coefficient times 9.81 m/s².

| Surface | Coefficient | Distance | Ticks to rest | Peak nose-down angle |
|---|---:|---:|---:|---:|
| Pavement | 0.91 | 9.5500 m | 192 | 0.06199 rad |
| Loose gravel | 0.46 | 15.9053 m | 320 | 0.03730 rad |

Use the build and test commands below and run `(cd build/wheel && ./dre_wheel --gravel)` for the gravel snapshot. On the same M 520 and compiler as WHEEL-001, all three synthetic schedules per surface matched the direct stop state exactly. The independent arithmetic-series check allows 1e-8 m of distance error. Tests cover cornering roll, reduced steering under braking, gear changes in both directions, pitch settling and a clean slalom on each surface. The slalom uses position triggers. Only the straight braking trial uses identical open-loop inputs.

The original render checksum returned to 24609255 after preserving control mode through reset. The Phase 01 frame samples below apply only to the reference drive. WHEEL-002 tests behavior without a speed claim. SDL presentation used the dummy driver. Real display latency, hardware counters and manual driving remain unmeasured.

## Phase 01 control contract

- `lane.hpp` owns the input tape, fixed clock and rules. Positive X points right and positive Z runs down the lane. Heading starts at zero radians. At 120 Hz update speed first, integrate heading using a bicycle model, then advance along the new heading. Throttle adds 4 m/s², coasting removes 0.25 m/s² and braking takes priority at 6 m/s². Speed is limited to 0–18 m/s. Steering uses ±0.32 radians with a 2.45 m wheelbase.
- The footprint is 3.8 × 1.7 m. Cone contact uses an oriented rectangle with a 0.17 m margin. The lane spans X ±7 m. Four 4 m openings alternate right and left. The car centre must stop at Z 62–70 m. The road edges and missed gates end the attempt. Trees and guardrails are scenery.
- The tape accelerates for 360 ticks, then coasts through eight 40-tick steering samples. Braking starts at tick 760. Tick 1080 resets the whole car. Pacing tests feed the same tape independently of rendering. Live input is sampled once per displayed frame with a 100 ms catch-up cap.
- `view.hpp` draws a 480×270 follow view using Astra's CPU box rasterizer. `main.cpp` owns display, verification, snapshots and frame sampling. Keep the game build separate from the chamber benchmarks. The local Astra headers are required even in headless mode.

## Reproduce the checks

```sh
build/wheel/dre_wheel --test
(cd build/wheel && ./dre_wheel --snapshot)
for run in 1 2 3; do /usr/bin/time -f '%M KiB' build/wheel/dre_wheel --frames; done
cmake -S games/07 -B /tmp/wheel-debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DDRE_DISPLAY=OFF -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer -no-pie"
cmake --build /tmp/wheel-debug
env -u LD_PRELOAD UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir /tmp/wheel-debug --output-on-failure
```

## WHEEL-001 · Replay and render baseline · 2026-12-18

Hypothesis — Tick-indexed inputs produce the same state under different frame schedules. Fixed stepping and the bicycle model are conventional controls. No novelty or comparative speed claim.

The control steps the tape directly. The candidate accumulates synthetic frame durations for 30, 60 and 144 Hz. All 1,200 tick states per schedule matched exactly in the same build, including position, speed, heading, gates and result. The independent stopping target allows 1 mm per coordinate and 1e-8 rad of heading error.

| Completed ticks | X m | Z m | Speed m/s | Gates |
|---|---:|---:|---:|---:|
| 360 | 0 | 18.0500 | 12 | 0 |
| 440 | 2.09754 | 25.6130 | 11.8333 | 1 |
| 680 | 0.16735 | 47.7419 | 11.3333 | 4 |
| 1000 | 0.16735 | 65.5859 | 0 | 4 |
| 1081 | 0 | 0 | 0 | 0 |

Straight-line bypass failed as intended. A repeated stopped view matched pixel for pixel after drawing a moving view. SDL dummy-driver presentation passed. The sandbox initially prevented LeakSanitizer from inspecting threads under ptrace. The identical headless CTest passed outside the sandbox with address, leak and undefined-behavior checks enabled.

Intel Core i5 M 520 at 2.40 GHz, Linux x86-64, GCC 16.2.1, C++20, Release `-O3 -DNDEBUG -ffp-contract=off`. Each process rendered two ticks per image, 50 warmup images and 500 timed images. Median uses the middle pair and percentiles use nearest rank. Physics, checksum, setup and SDL presentation are outside the render timer. Peak RSS covers the process.

| Run | Median ms | p95 ms | p99 ms | Peak KiB |
|---|---:|---:|---:|---:|
| 1 | 2.173 | 2.643 | 3.128 | 6196 |
| 2 | 2.180 | 2.566 | 2.862 | 6176 |
| 3 | 2.180 | 2.738 | 2.993 | 6228 |

All three frame checksums were 24609255. Hardware counters unavailable. The result supports schedule independence for this fixture only. Physical display refresh, live keyboard feel, other CPUs and full county workloads remain untested.
