# 04 · The Infinite Cathedral

[Seven-game roadmap and handoff instructions](README.md) · Multidimensional puzzle horror

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

A cathedral changes its spatial rules as you cross thresholds. A window shows the inside of a room too large to fit the nave. Learning the rule behind that contradiction is how you escape.

**Loop** — Observe a contradiction → predict a transformation → change viewpoint or cross a threshold → test the prediction → unlock the next chapel.

## Starting point

Inspect the World Lab hypergeometry and alternative geometry experiments. Begin with a discrete room graph and explicit coordinate mappings. Give collision, rendering and interaction the same mapping.

**Next action** — Specify a chapel with two doors returning to different orientations of the nave. Tabulate entry position, orientation, exit and inverse for both crossings.

## Proposed milestones

- [ ] Test round trips, boundary cases and repeated crossings headlessly. Include an ordinary corridor as a control.
- [ ] Build a playable loop with an asymmetric stained-glass landmark, audible cue and safe reset.
- [ ] Add a perspective puzzle and recursive hall with a bounded draw depth. Test visibility and collision at thresholds.
- [ ] Prototype a fourth-dimensional slice or hyperspherical room. Compare it with simpler Euclidean and Pythagorean puzzles.
- [ ] Evaluate Kaluza-inspired representations and DREM+ only where they improve an identified puzzle or verified computation. Add observation-driven changes and horror pacing.

**First playable acceptance test** — A player can infer the route from landmarks, solve the loop and return. Repeated inverse crossings stay within a declared tolerance. Saving on either side preserves the correct room.

**Scope and unresolved choices** — Choose one spatial rule per early room. Leave continuous 4D traversal and the generation of an endless cathedral for later.

**Shared DRE candidates** — Coordinate transforms, portal visibility, spatial queries and numerical error tests.

## Session log

- 2026-12-18 · Design handoff created from the planning discussion. No code or runtime measurements for this game. Start with the next action above. Record future work using the [handoff format](README.md#session-handoff).
