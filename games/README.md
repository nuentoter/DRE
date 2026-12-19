# DRE Seven

Seven games selected for the Differential Reality Engine, in planning order. Each linked file is the continuing design and work record for one game. Game 07 has a playable [12-district county](07/README.md) with Phase 10 mail on DREMBG. Game 02 has a local traversal prototype. The other five are design plans. The numbers express order, not build dependencies. The user can continue any title by number.

| Game | Design and session notes | Genre | First demonstration |
|---|---|---|---|
| 01 | [The Hollow Crown](01-the-hollow-crown.md) | Gothic dungeon crawler RPG | Five-room escape |
| 02 | [The Walled City](02-the-walled-city.md) | Cyberpunk immersive simulation | Two ways through one block |
| 03 | [Blackwater](03-blackwater.md) | Submarine survival simulation | Survive a leak |
| 04 | [The Infinite Cathedral](04-the-infinite-cathedral.md) | Multidimensional puzzle horror | Solve a folded chapel |
| 05 | [The Last Frontier](05-the-last-frontier.md) | Space exploration and trading | Profitable flight between stations |
| 06 | [As Above, So Below](06-as-above-so-below.md) | Animistic survival RPG | A grove remembers a choice |
| 07 | [For the Love of the Wheel](07-for-the-love-of-the-wheel.md) | Open-world driving, racing and exploration | Explore Saint Alder County and deliver Birch Falls mail |

## Development maps

Each title above opens its continuing note. The development map in each note connects a proposed layout and state model to observable milestones. The checklists track completion. A prototype only counts for the behavior it demonstrates.

| Game | Current evidence | Next check |
|---|---|---|
| [01](01-the-hollow-crown.md#development-map) | Design | Key ownership and a refused unlock |
| [02](02-the-walled-city.md#development-map) | Atlas traversal | Four resident schedules for the courier route |
| [03](03-blackwater.md#development-map) | Design | Power shedding during a leak |
| [04](04-the-infinite-cathedral.md#development-map) | Design | Invertible nave crossings |
| [05](05-the-last-frontier.md#development-map) | Design | Braking and docking ledger |
| [06](06-as-above-so-below.md#development-map) | Design | Two harvest histories |
| [07](07-for-the-love-of-the-wheel.md#development-map) | Phase 10 parcel route | Verify sprint checkpoints, finish order and ghost playback |

[Play Game 07 and reproduce its tests](07/README.md)

## Resume in ChatGPT or Codex

> Continue DRE game 07 in nuentoter/DRE. Compare GitHub main and DREMBG with local HEAD and working changes. Read games/README.md and the newest linked game note and session log, including DREMBG. Summarize the last verified result and work on the next unchecked step. Test what changed, update the same note, push the working branch and verify the remote commit.

Substitute any game number. For another branch, compare its notes with main and preserve newer work on either side. If the folder is missing locally, use `git fetch origin` and `git show origin/main:games/README.md` without switching a dirty checkout. Check the latest working branch and commit in the log. A prompt cannot see unpushed work on another machine. Mention any local-only changes explicitly.

## Shared engineering plan

Follow [DRE instructions](../AGENTS.md), [constitution](../CONSTITUTION.md), [engine roadmap](../ROADMAP.md) and [current research](../docs/research/NEXT.md). Check foundation verification before game integration. Game milestones live here, separate from research completion. Prefer reusable improvements in DRE with regression tests. Keep game rules, resources and saves isolated from experimental renderers.

- 01 supplies interaction, inventory and saves for 02, 03 and 04. Crowd scheduling from 02 can support 06 and 07. Helm systems from 03 and transform work from 04 may support 05. Regional state from 05 can serve 06 and 07. Validate each transfer independently.
- Target older Linux x86-64, 4 GB RAM, C++20, CMake/Ninja and SDL2 software output. Keep a scalar path and display-free tests. Avoid mandatory GPU, Vulkan, AVX or new runtime dependencies.
- Start at 480×270 internally, try 320×180 and 640×360, scale to 1366×768. Aim for 30 FPS (33.33 ms), stretch to 60 FPS (16.67 ms) for racing. Measure on Ironlake hardware before promising performance.
- [Astra](https://github.com/nuentoter/DRE/blob/dre-astra/astra/README.md) is separate. Its 192 pedestrians and roughly fivefold fixed-view median improvement were measured in a specialized server benchmark. Moving views invalidate the backdrop. Measure fixed, moving and worst-case routes separately, including presentation on the target laptop.
- Keep conventional controls for experiments. Record deterministic inputs, build flags, CPU, resolution, warmup, sample count, median/p95/p99, memory, correctness, temporal stability, limits and failures. Use DREM+ only when equivalent work is verified. Never infer a speedup from a shorter expression.

## Session handoff

Read the latest user direction and game log first. Retain earlier decisions and rejected experiments with their reasons. Keep scope changes distinct from proposed ideas. At the end of each work session, refresh status and next action, check only demonstrated steps, then append a dated entry. Link shared changes from affected games. Keep the log in the same change as the work when possible. Follow repository push permissions.

```md
### YYYY-MM-DD · Game NN · milestone
- Branch, base SHA, relevant implementation commit or PR, changed paths and local-only work
- Goal, effort spent if tracked, what changed and why
- Verified result, exact build/test commands, fixtures, hardware and evidence
- Failures, rejected approaches, untested paths and blockers
- Scope decisions, remaining work and dependencies
- Next concrete action and observable pass condition
```
