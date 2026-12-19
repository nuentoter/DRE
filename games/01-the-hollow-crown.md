# 01 · The Hollow Crown

[Seven-game roadmap and handoff instructions](README.md) · Gothic dungeon crawler RPG

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

Explore a ruined kingdom in first person. A royal tomb doubles as a shortcut back to safety. Spend a scarce healing item now or risk carrying the crown through one more locked gate. The pleasure is learning how the floor fits together.

**Loop** — Enter a seeded floor → read landmarks → fight or evade → collect a key and loot → open a shortcut → return to bank progress.

## Starting point

Use the World Lab Labyrinth for movement, collision and a gate, and the Throne Room as an architectural reference. Separate persistent room IDs from render geometry. Start with a hand-authored map so generation failures can be isolated.

**Next action** — Draw a five-room graph with a start, key, guard, locked gate and exit. Specify legal moves, item ownership and one replay that wins.

## Proposed milestones

- [ ] Represent interactions and inventory in a deterministic headless fixture. Check that walking into a locked door leaves state unchanged.
- [ ] Add first-person movement, pickup prompts and one readable enemy attack. Implement damage, healing, death and retry.
- [ ] Serialize seed, player state, opened gates, defeated guards and remaining loot. Compare a loaded run with uninterrupted play.
- [ ] Generate connected floors with reachable keys. Test many seeds and report any dead ends with the failing seed.
- [ ] Expand equipment, monsters, traps, treasure and gothic rooms. Introduce one optional spatial anomaly after ordinary navigation works.

**First playable acceptance test** — A player can clear the floor, save after opening the shortcut, reload and escape without duplicating loot. An unarmed player can avoid the guard.

**Scope and unresolved choices** — Start with one character. Party size, combat timing and permanent death remain open. Reserve extensive dimensional mechanics for game 04.

**Shared DRE candidates** — Reusable interaction prompts, inventory, state serialization, collision and deterministic maps.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).
