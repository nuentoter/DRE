# Hill demake reuse review

The local donor project is **Hill demake**, in `~/newtest/hill-demake`. Its README describes a C11/SDL2 driving game. Its native driving code depends on global state including terrain, water, wheel contacts and the selected build. Wheel keeps simulation state on each car at 120 Hz. The two projects can build independently.

## What transferred

| Hill demake source | Wheel adaptation |
|---|---|
| `src/vehicle_specs.h`, `src/vehicle_builds.h` | Rounded mass, dimensions, tyre radius, torque, steering, suspension and ratio tables in `fleet.hpp`. Stable vehicle IDs and a reversible 1.22 gearing multiplier. Wheel applies the multiplier to the final drive in both ranges. |
| `src/classic_body.h` | Timber Pickup bed, cab and body panels and Mesa Scout windscreen, seats and roll bar adapted to Astra in `offroad.hpp`. |
| `src/vehicle_dynamics.h` | Two forward ratios for off-road models, transfer range, grade, open and locked axle capacity, torque engagement response, four wheel speeds and spin. The signed reverse selector is new. |
| `src/suspension_physics.h` | Digressive compression and rebound, progressive bump response adapted to the pitch and roll springs. |
| `src/garage.h` and build selection | Vehicle cycling and a single parked build in the existing Birch Falls garage. Existing WHEEL1 records still identify the hatchback. |

Hill demake documents the first three bodies, rims and tyres as recovered commercial meshes. No extracted geometry, skins, audio or generated mesh arrays are included. Alder Wagon, Falls Utility and Boreal Long use new bodywork with the box wagon, hardtop and long wagon parameter sets. Wheel generates its own rotating wheels. All six vehicles share the existing cockpit.

The off-road models retain slow trail gearing and speed limits of 7.5–8 m/s. The starter hatchback retains its three-speed road tune. Axle loads use pitch and roll estimates on a shared surface. Grade comes from the road centre. Wheel still lacks independent terrain contacts, airborne dynamics, per-wheel surface sampling and full body collision. The cone and braking fixtures remain hatchback controls.

## Reuse candidates in dependency order

1. Start with the donor's isolated ten-station course in `src/vehicle_course.h`, `docs/VEHICLE_COURSE.md` and `tests/course_session_test.py`. Port the turning pad and split-grip lane before tuning tyre coefficients. Keep the course independent of the garage save.
2. Use `src/ground_surfaces.h`, `src/vehicle_collision.h` and `src/collision_math.h` when road sectors can return material and height under each tyre. Compare wheel travel and breakover against the donor's suspension and contact baselines. Recompute expected results for Wheel's vehicles.
3. Reuse `src/winch.h` and `src/rollover.h` for recovery after introducing persistent anchor IDs and supported poses. Resolve anchors by sector and index after eviction.
4. Adapt `src/vehicle_water.h` after adding water height and intake points. The existing submerged-intake and engine recovery checks provide a test plan. Keep the donor's original terrain, audio and extracted models out of the build.
