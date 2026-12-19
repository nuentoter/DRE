# 04 · The Infinite Cathedral

[Seven-game roadmap and handoff instructions](README.md) · Multidimensional puzzle horror

**Status** — Concept recorded. No gameplay milestone verified. Working title and proposed implementation. Preserve the selected game concept.

## Player experience

A cathedral changes its spatial rules as you cross thresholds. A window shows the inside of a room too large to fit the nave. Learning the rule behind that contradiction is how you escape.

**Loop** — Observe a contradiction → predict a transformation → change viewpoint or cross a threshold → test the prediction → unlock the next chapel.

## Starting point

Inspect the World Lab hypergeometry and alternative geometry experiments. Begin with a discrete room graph and explicit coordinate mappings. Give collision, rendering and interaction the same mapping.

**Next action** — Specify a chapel with two doors returning to different orientations of the nave. Tabulate entry position, orientation, exit and inverse for both crossings.

## Development map

**Folded chapel** — The nave has two thresholds. One rotates the returning view a quarter turn, the other reverses it. A split stained-glass rose identifies the original wall.

**Proposed structure** — Store room ID, local pose, orientation and entered portal. One transform table serves movement, visibility and interaction. Save local state and the puzzle switches. Keep an ordinary corridor as the reference.

| Stage | Demonstration to advance |
|---|---|
| 01 · Threshold algebra | Compose each crossing with its inverse and test repeated round trips, including near a jamb. |
| 02 · Chapel loop | Identify the original nave from the rose and sound cue. Return after saving on either side. |
| 03 · Recursive puzzle | Solve a perspective lock with a bounded view depth and reachable reset. |
| 04 · Dimensional trial | Compare one slice-based puzzle with an ordinary version using the same objective. |
| 05 · Horror pacing | Trigger one observation-dependent change and demonstrate a repeatable escape after reload. |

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

### 2026-12-18 · Game 04 · Development map

Expanded this note locally on DREMBG at `b49df7d` from GitHub main `d75dfed`. The table proposes staged checks. Gameplay milestones remain open. Next, specify a chapel with two doors returning to different orientations of the nave. Tabulate entry position, orientation, exit and inverse for both crossings.
