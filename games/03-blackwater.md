# 03 · Blackwater

[Seven-game roadmap and handoff instructions](README.md) · Submarine survival simulation

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Captain a damaged submarine beneath an alien ice shelf. Read analog instruments and listen for sonar echoes while deciding whether to power life support, pumps or propulsion. A dark contact may be an animal or a submerged ridge.

**Loop** — Plot a course → allocate power → interpret signals → contain failures → recover samples and return to a safe berth.

## Starting point

Use a fixed helm as a test for retained scenery. Needles, warning lamps and moving sonar traces invalidate their old and new screen regions. Compare against a full repaint. Keep simulation time independent of presentation.

**Next action** — Sketch a power diagram for a battery, motor, pump and oxygen system. Write a timed leak scenario with one recovery sequence and one failure sequence.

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
