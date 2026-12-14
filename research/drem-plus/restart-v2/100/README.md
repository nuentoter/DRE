# DREM+100 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 100/run.py --out /tmp/drem-new-100`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520000, 10 mixing rounds, 24576 observations, 32775 checkpoint bytes, process peak 15832 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|2110115|1370218|1905456|1970560|
|C0|2153118|1388250|1968303|2131444|
|D0|2241525|1356174|1750980|2013595|
|L0|2059047|1410053|2003465|2215313|
|P0|2329562|1453373|1856333|2069707|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|6.784|[5.508, 7.448]|0.943|-41.219|
|C0/D0|-2.422|[-3.648, -1.415]|1.124|-46.198|
