# DREM+104 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 104/run.py --out /tmp/drem-new-104`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520400, 10 mixing rounds, 3472 observations, 32775 checkpoint bytes, process peak 16440 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|404988|180159|242671|271789|
|C0|635320|397868|582150|695721|
|D0|627898|398216|533219|604957|
|F0|1063120|643242|942726|1086414|
|L0|681419|403535|583227|623177|
|P0|293995|179849|261462|302277|
|S0|332048|181625|256033|278077|
|W0|631221|386660|541702|598677|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-118.499|[-120.273, -115.887]|2.039|-175.745|
|C0/P0|-120.952|[-124.944, -117.985]|2.227|-302.649|
|S0/P0|-0.218|[-0.619, 0.359]|0.979|-35.280|
|W0/P0|-114.408|[-116.771, -112.942]|2.072|-210.813|
|F0/P0|-255.068|[-258.749, -251.126]|3.606|-404.528|

## [Fixture 1](1.csv)

Seed 520400, 10 mixing rounds, 33792 observations, 32775 checkpoint bytes, process peak 16296 KiB. Best conventional A0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|1231928|676232|878342|945617|
|C0|1006544|701819|985689|1069844|
|D0|964428|676609|854545|922098|
|F0|1415040|917221|1245348|1273446|
|L0|1172040|723727|996074|1139105|
|P0|1280611|829467|1074299|1237790|
|S0|956788|676968|839132|941635|
|W0|1028227|691273|848147|995982|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|18.967|[18.080, 20.287]|0.795|-22.322|
|C0/A0|-4.221|[-5.211, -3.210]|1.122|-62.247|
|S0/A0|0.107|[-1.616, 1.938]|0.955|-40.933|
|W0/P0|17.268|[16.231, 18.191]|0.789|-20.912|
|F0/P0|-10.773|[-11.544, -9.689]|1.159|-56.606|
