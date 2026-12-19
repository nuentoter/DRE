# 02 · The Walled City

[Seven-game roadmap and handoff instructions](README.md) · Cyberpunk immersive simulation

**Status** — Local traversal prototype verified. The courier contract is still unimplemented. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Build a city inside one vertical block. A courier knows a route through the laundry, a vendor knows who controls the lift, and the street below carries on while you choose whom to trust.

**Loop** — Take a contract → observe routines → bargain, sneak or find another route → deliver information → see how the block responds.

## Starting point

Use the local [Atlas district](../research/atlas/README.md) for traversal. It has 153 shop buildings, 767 apartments, 107 stairwells, 153 fire escapes and three rear connections. Persistent identities, free navigation and decision-making require separate work. Use stable IDs for residents, doors and floors.

**Next action** — Bind one existing market, staircase, apartment and service passage to stable IDs. Write a delivery with two solutions, one paid and one based on timing a patrol.

## Development map

**Courier block** — Market vendor → laundry stairs → apartment recipient. A timed service passage bypasses the toll. A porter collects payment and a neighbour witnesses the handoff.

**Proposed structure** — A clock advances four resident schedules. Door policy reads time, identity and payment. A delivery ledger owns parcel custody, witness memory and a single receipt. Save the clock, door exceptions and ledger together.

| Stage | Demonstration to advance |
|---|---|
| 01 · Resident clock | Replay a day for vendor, porter, recipient and neighbour and predict all four locations at handoff. |
| 02 · Two delivery routes | Pay the porter or cross during the patrol gap. Both runs deliver the same parcel once. |
| 03 · Persistent block | Leave, save and reenter. Compare schedules with uninterrupted simulation and reject a second payment. |
| 04 · District consequences | A workshop shortage changes one price and one faction access rule. |
| 05 · Population scale | Compare full schedules with deferred events on a recorded walk and a stationary view. |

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

### 2026-12-18 · Game 02 · Development map

Expanded this note locally on DREMBG at `b49df7d` from GitHub main `d75dfed`. The table proposes staged checks. Gameplay milestones remain open. Next, map a market, staircase, apartment and service passage. Write a delivery with two solutions, one paid and one based on timing a patrol.

Rechecked the existing local build with `ctest --test-dir build/atlas --output-on-failure`. Both tests passed. The local Atlas and Astra sources are untracked here. The traversal checks do not exercise delivery, payment or witness memory.
