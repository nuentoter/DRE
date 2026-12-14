# DRE-Math+ evidence index

The [Epoch V restart](restart-v2/README.md) is a separate campaign. The commands and table below describe the preserved first pass.
Before restarting any iteration, use the [evidence foundation](foundation/README.md) and [Epoch V Phase 0](../../docs/research/DREM_EPOCH_V.md).
Read [continuity](CONTINUITY.md), [notation](NOTATION.md), [measurement protocol](epoch5/protocol.md), [commands](epoch5/validation.md) and the [scientific journal](../../docs/research/DREM_SCIENTIFIC.md). No formal validation or production promotion.

From this directory run `python3 replay.py --out /tmp/drem-new` with a fresh path to replay historical batches once and 096–110 in order with fresh training. Requires Linux, GNU time and timeout, GCC supporting C++17 plus C++20 for the isolated DRE adapter, Python 3.11+, NumPy, SciPy and NetworkX. Use --repeat 3 for historical triplicates. For example `python3 replay.py --range 103 110 --out /tmp/drem-held` uses recorded 097 when training is absent. Individual run.py wrappers use the same implementation. Replays of exposed holdouts cannot provide fresh independent validation. Run python3 audit.py only with the original local archive.

|IDs|Implementation and execution|Decision|
|---|---|---|
|001–050|11 historical batches including closure, replayed|Screens. 003 storage, 005/018 distances, 014 dynamic dedup failed|
|051–065|Audit, 052 and 053–064 replayed, 065 synthesis|Partial protocols. 058,063,064 failed|
|066–080|Five replay batches plus synthesis|Aggregate limits, 070 partial, 071 and 074 failed|
|081–095|Two native batches replayed|Reduced checks, incomplete selector, no integrated gate|
|096–100|Executed screens|Classification, crossover, finite contracts and roundtrip supported within fixture|
|101–105|Executed screens|Hybrid joint win failed, fallback checked, weak selector result, churn bounded, trivial forecast ties|
|106–108|Executed screens|Depth and bridge correct after repair, both add cost. Adversarial median bound held|
|109–110|Executed integrated and frozen screens|Both speed gates failed, no deployment|
|111|[Locality study](111/README.md) executed and screened|No paid sample selected on holdout. Forced switches lost on validation|
|112|[Coverage and map lifetime](112/README.md) executed and screened|Reuse helped. No block mode qualified for policy fitting|
|113|[Translation and filling](113/README.md) executed and screened|Removing translation failed to close the gap. Demand filling saved work within the block paths.|
|114|[Equal-work scheduling](114/README.md) executed and screened|The eager versus demand ranking reversed with build settings. Direct computation won both final families.|
|115 onward|Proposed only|See [next prompt](../../docs/research/DREM_NEXT.md)|

The recovered historical manifest maps exact batch membership. Recheck contains a new one-pass JSON snapshot. No original result replaced. Each Epoch V directory contains executable Python entry, protocol, raw CSV by family, environment, summary and report. Shared native implementation in epoch5 avoids drift. A fixed policy oracle chooses the lowest measured median across D/P/A/C/H and update choices, including adaptive A. It has hindsight across rounds, no per-tick clairvoyance. Pair keys AD etc. mean direct-event A savings relative to D. Selection consults a coarse table, with all online costs charged. No measured benefit beyond conventional controls. No timing isolation for individual bookkeeping operations.
