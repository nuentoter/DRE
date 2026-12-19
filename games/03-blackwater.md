# 03 · Blackwater

[Seven-game roadmap and handoff instructions](README.md) · Submarine survival simulation

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Captain a damaged submarine beneath an alien ice shelf. Read analog instruments and listen for sonar echoes while deciding whether to power life support, pumps or propulsion. A dark contact may be an animal or a submerged ridge.

**Loop** — Plot a course → allocate power → interpret signals → contain failures → recover samples and return to a safe berth.

## Starting point

Use a fixed helm as a test for retained scenery. Needles, warning lamps and moving sonar traces invalidate their old and new screen regions. Compare against a full repaint. Keep simulation time independent of presentation.

**Next action** — Sketch a power diagram for a battery, motor, pump and oxygen system. Write a timed leak scenario with one recovery sequence and one failure sequence.

## Development map

**Leak watch** — Battery → distribution board → propulsion, pump and air system. The helm chooses loads. A hull breach adds water until isolated.

**Proposed structure** — Advance a fixed clock, allocate available power, apply flows, then update depth and oxygen. Instruments read the resulting state. Save breaker positions, damage, resources and elapsed time.

| Stage | Demonstration to advance |
|---|---|
| 01 · Power balance | Bound each draw by supply. Replay the same breach with motor on and motor shed. |
| 02 · Helm | Use switches to keep the pump and air circuit alive. Ignoring the alarm loses the boat. |
| 03 · Return under ice | Follow sonar landmarks home after isolation. Verify gauges across a reload. |
| 04 · Crew repairs | Assign a spare and a repairer, save mid-repair and finish without consuming two spares. |
| 05 · Expedition | Finish a limited-supply sortie with one ambiguous sonar contact and a logged diagnosis. |

## Proposed milestones

- [ ] Implement bounded power allocation, depth, oxygen, flooding and a clock. Log each change and check resource balances.
- [ ] Build the helm with gauges, alarms and working switches. Provide clear feedback when a breaker trips.
- [ ] Add sonar returns, underwater terrain and a short navigation objective beneath the ice.
- [ ] Add walkable repair stations, spare parts and crew assignments. Persist damage and orders.
- [ ] Introduce biological encounters, conflicting sensor clues and expeditions with limited supplies.

**First playable acceptance test** — Navigate home after isolating a leak by shedding motor load. Ignoring the alarm causes a reproducible failure. Gauge values agree with saved simulation state after reload.

**Scope and unresolved choices** — One vessel and one incident first. Decide crew autonomy and damage detail after the emergency is fun to solve.

**Shared DRE candidates** — Instrument widgets, resource networks, fault propagation and precise redraw tests.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).

### 2026-12-18 · Game 03 · Development map

Expanded this note locally on DREMBG at `b49df7d` from GitHub main `d75dfed`. The table proposes staged checks. Gameplay milestones remain open. Next, sketch a power diagram for a battery, motor, pump and oxygen system. Write a timed leak scenario with one recovery sequence and one failure sequence.
