# DREM+107 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 107/run.py --out /tmp/drem-new-107`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520700, 10 mixing rounds, 24576 observations, 32775 checkpoint bytes, process peak 16780 KiB. Best conventional A0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|585008|592015|827307|851878|
|B0|1406124|1411606|1747827|2042389|
|C0|616092|612605|852028|923898|
|D0|682657|594000|690210|815656|
|H0|627493|603687|894154|949430|
|L0|629175|622711|765462|895412|
|P0|634995|637129|799679|991510|
|S0|602887|590545|725842|863912|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|7.509|[6.817, 8.407]|0.863|-44.884|
|C0/A0|-3.619|[-4.795, -1.678]|1.030|-59.897|
|S0/A0|-0.370|[-1.358, 1.211]|0.877|-63.268|
|H0/P0|4.342|[3.622, 5.597]|1.118|-52.398|
|H0/D0|-2.969|[-4.217, -1.799]|1.295|-51.812|
|B0/H0|-132.817|[-134.996, -130.789]|1.955|-236.702|
