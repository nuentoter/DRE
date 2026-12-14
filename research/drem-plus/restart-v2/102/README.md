# DREM+102 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 102/run.py --out /tmp/drem-new-102`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520200, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16216 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|126506|126995|163809|177320|
|C0|356397|369605|495013|570606|
|D0|376778|376554|464369|516288|
|L0|410347|368569|440461|557469|
|P0|192472|126952|154573|175361|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-191.483|[-196.184, -187.275]|3.004|-270.282|
|C0/P0|-186.451|[-189.935, -185.107]|3.202|-342.594|
