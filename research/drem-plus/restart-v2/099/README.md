# DREM+099 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 099/run.py --out /tmp/drem-new-099`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 519900, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 14904 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|151525|126668|151079|153632|
|C0|384216|367537|467365|541041|
|D0|441943|370799|473632|512862|
|L0|378039|361500|485809|597202|
|P0|155024|126625|163281|194902|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-189.503|[-193.163, -187.556]|2.901|-298.330|
|C0/P0|-186.154|[-190.160, -184.217]|2.862|-295.550|
