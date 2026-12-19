# 02 · The Walled City

[Seven-game roadmap and handoff instructions](README.md) · Cyberpunk immersive simulation

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Build a city inside one vertical block. A courier knows a route through the laundry, a vendor knows who controls the lift, and the street below carries on while you choose whom to trust.

**Loop** — Take a contract → observe routines → bargain, sneak or find another route → deliver information → see how the block responds.

## Starting point

Study Lantern Lane on dre-astra. Its 192 moving cutouts follow streams. Persistent identities, free navigation and decision-making require separate work. Use stable IDs for residents, doors and floors.

**Next action** — Map a market, staircase, apartment and service passage. Write a delivery with two solutions, one paid and one based on timing a patrol.

## Proposed milestones

- [ ] Define a clock and four named residents with home, work, trade and access rules. Record deterministic events.
- [ ] Connect street and upper floor with two traversable paths. Add dialogue, payment, an item exchange and a witness.
- [ ] Simulate absent residents through scheduled events. Check reentry against a continuously simulated small block.
- [ ] Add shops, factories, underground passages, factions, criminal groups and consequences for access and prices.
- [ ] Scale toward thousands of residents only after measuring active and distant simulation separately. Compare fixed and walking cameras.

**First playable acceptance test** — Complete the same delivery by either route. Leave the district, save and return. Payment happens once, the witness remembers and residents occupy plausible locations.

**Scope and unresolved choices** — Start with one block. Procedural organizations and citywide economics follow the authored contract. Decide how openly the player can inspect schedules.

**Shared DRE candidates** — Crowd representation, navigation graphs, event schedules, trading and regional persistence.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).
