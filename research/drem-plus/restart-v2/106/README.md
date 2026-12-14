# DREM+106 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 106/run.py --out /tmp/drem-new-106`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520600, 10 mixing rounds, 24576 observations, 32775 checkpoint bytes, process peak 16780 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|717029|582575|647702|807264|
|C0|584438|609510|904474|1005625|
|D0|757459|581213|739780|887777|
|H0|701602|603460|680068|814493|
|L0|612023|621675|760921|937042|
|P0|645730|632779|728176|899151|
|R0|726977|630390|775871|1018623|
|S0|627260|588447|686048|863703|
|T0|687636|623520|725500|990033|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|7.926|[7.083, 9.026]|1.016|-42.338|
|C0/D0|-4.404|[-7.212, -3.402]|1.223|-53.307|
|S0/D0|-1.062|[-2.030, -0.590]|0.927|-47.728|
|H0/P0|4.981|[4.359, 5.188]|0.934|-43.157|
|H0/D0|-4.316|[-4.907, -2.491]|0.919|-31.295|
|R0/H0|-4.266|[-5.471, -3.420]|1.141|-67.085|
|T0/H0|-3.554|[-4.579, -2.175]|1.067|-60.065|
