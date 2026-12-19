# 05 · The Last Frontier

[Seven-game roadmap and handoff instructions](README.md) · Space exploration and trading

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Start in a small modular freighter. A station pays a premium for ore, but fuel, travel time and pirates can erase the profit. Discover distant systems through trade, mining, salvage and faction politics.

**Loop** — Study markets → plan a burn → fly and dock → trade or salvage → upgrade the ship → chart another route.

## Starting point

Reuse instrument and power concepts from Blackwater. Keep sector addresses separate from local flight coordinates. Compare simplified orbital updates with a deterministic reference before accelerating time.

**Next action** — Define two stations, one cargo, a fuel budget and a route. Write a transaction ledger and a braking example that can be checked by hand.

## Proposed milestones

- [ ] Build fixed-step Newtonian thrust, coasting and docking. Check drift across local origin changes.
- [ ] Add a cockpit, prices, cargo capacity, fuel and a repeatable round trip. Reject partial transactions that would corrupt balances.
- [ ] Generate stable system IDs and planets from seeds. Save only changes where reconstruction is verified.
- [ ] Add modular ships, mining, salvage, piracy, combat, faction standing and evolving economies.
- [ ] Test orbital motion, time acceleration and low-poly planetary descent separately before combining them.

**First playable acceptance test** — Fly between stations, dock and profit from a delivery. Reload during coasting and finish with the same cargo and balance. Crossing a sector boundary produces no visible jump.

**Scope and unresolved choices** — Begin with local flight. Interstellar travel rules, orbital realism and seamless landings remain design decisions.

**Shared DRE candidates** — Large coordinates, procedural sectors, cockpit interfaces, trading and simulation at multiple time scales.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).
