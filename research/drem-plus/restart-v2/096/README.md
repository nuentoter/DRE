# DREM+096 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 096/run.py --out /tmp/drem-new-096`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 519600, 10 mixing rounds, 4096 observations, 32775 checkpoint bytes, process peak 15128 KiB. Best conventional A0, fixed oracle P0.
Entropy 3.0 bits, matching neighbor fraction 0.972441.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|392957|237022|349734|372353|
|D0|852834|442038|656233|683750|
|L0|764127|452109|669937|721743|
|P0|434194|241057|352347|361906|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-88.331|[-90.203, -83.614]|1.862|-168.729|

## [Fixture 1](1.csv)

Seed 519600, 10 mixing rounds, 4096 observations, 32775 checkpoint bytes, process peak 15296 KiB. Best conventional P0, fixed oracle P0.
Entropy 3.0 bits, matching neighbor fraction 0.125092.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|308191|230392|279771|347859|
|D0|782646|431057|537700|660729|
|L0|580768|443465|561995|713809|
|P0|329999|229452|327513|370116|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-87.874|[-89.839, -85.218]|1.642|-139.591|
