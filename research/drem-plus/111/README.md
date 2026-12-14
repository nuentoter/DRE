# DREM+111 · Buying locality information

[Registered methods](protocol.md) · [Freeze](freeze.md) · [Forced validation outcome](sensitivity/results.md) · [Final paired outcomes](final/paired.json)

This standalone screen continues the [v2 archive](../restart-v2/README.md) on the M520. The first three stages and policy were frozen at 2997bfc before generating the final streams. No change to DRE production code. The separate sensitivity experiment is exploratory and uses only validation inputs.

## Replay

Run from research/drem-plus/111 using Python 3.11+, little-endian Linux x86-64 and GCC. Each stage refuses an existing output directory.

```sh
python3 verify.py
python3 test111.py
python3 run.py train --out /tmp/d111-train
python3 analyze.py /tmp/d111-train
python3 run.py validation --out /tmp/d111-validation
python3 analyze.py /tmp/d111-validation
python3 sensitivity.py /tmp/d111-forced
python3 ablation.py
python3 run.py final --out /tmp/d111-final
python3 analyze.py /tmp/d111-final
```

The recorded run used train, validation, sensitivity and final as destinations. Validation and final replay default to the archived train/model.json. Supply --model /tmp/d111-train/model.json to evaluate fresh training separately. The forced build uses the archived validation lock and a single substitution in bench.cpp. ablation.py reads the archived forced results. verify.py regenerates streams, checks matching and prefix constraints, and reconstructs summaries and intervals. No replays of these exposed inputs count as new holdouts.

## Definitions and evidence

Logical cell i maps to physical key π(i). A vote is one when floor(π(i)/16) equals floor(π(j)/16) for a pair of adjacent requests. For example physical keys 15 and 16 give zero. Defining an equivalence on keys does not imply a bound on blocks touched throughout the trace. Only L needs the inverse permutation, charged every trial. It caches the same immutable mixed value as P evaluates. M memoizes a single value per logical key using 65536 as an empty sentinel outside the 16-bit range. D materializes all mixed values. Updates affect an independent residual layer so immutable caches stay valid.

For logical index i in 0..16383, begin with i+seed. Repeat x ← (x XOR floor(x/8192)) × 2654435761 modulo 2^32 ten times and take x modulo 65536. Add current residual and the position of agent (i+1) modulo 256. At tick t each agent moves to (old position + old right neighbor position + agent index + t) modulo 16384. The maximum observation is below 2^32. The v7 state checkpoint of 32774 bytes excludes layout, transient caches, agent history and observation stream. It guarantees terrain reconstruction only.

A fixture is a little-endian uint32 seed, mapping, residuals, eight pairs of count-prefixed update and request lists, then one independent expected word per query. Python uses unbounded integers with explicit reductions. Case arrays list seed, size or final family, scatter flag, shuffle flag and suffix reversal flag. CSV number equals zero-based position in summary.json and locked.json. Times arrays list cold, median, p95 and p99 ns. Pair arrays give S savings in percent relative to the named mode, bootstrap lower and upper endpoints, then p95 ratio. Signed ns is candidate minus K, positive for additional cost. Per-fixture oracle is fastest fixed P,D,L,M by median. Peak RSS in KiB includes reference and possible inherited launcher high water. Selection timing includes clock reads. No counter access attempted. Synthetic tests do not establish general speed, spatial complexity or novelty.

## Decision

Failed speed gate and failed incremental feature gate. S declined all 32 final samples. Both policies selected M throughout. Median sums over four conditions per paired seed-round, in ns, are shown alongside paired percentage savings. The paired estimator can differ in sign from a comparison of marginal medians.

|Family|K control|S|S savings [95% CI]|p95 ratio|
|---|---:|---:|---:|---:|
|Sawtooth|1274893|1278000|−0.727 [−1.398,0.364]|1.010|
|Double burst|1363159.5|1360394.5|−0.136 [−0.625,0.686]|0.989|

The forced analysis changed choice on eight validation cases, losing on all eight even with the vote supplied at no cost. This leaves feature value unresolved when the competing layout is already available or when blocks can actually win. See the [journal](../../../docs/research/DREM_SCIENTIFIC.md) for interpretation.

Verification by stage reproduced stream hashes and analysis for 93840 mode-rounds including cold, 1447649280 word comparisons, peak 19800 KiB. Sensitivity repeats validation data. python3 test111.py verified paid positive, paid negative and refusal branches with synthetic fits under UBSan. No ASan. Production CTests reran with ctest --test-dir /tmp/dv/Release --output-on-failure and Debug in place of Release, 54/54 including SDL and 42/42 headless. CTest excludes the standalone experiment.
