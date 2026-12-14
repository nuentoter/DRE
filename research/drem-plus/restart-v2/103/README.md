# DREM+103 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 103/run.py --out /tmp/drem-new-103`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520300, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16216 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|136780|126144|165908|179144|
|C0|378092|361671|457532|517323|
|D0|446301|367580|438223|472210|
|L0|366980|347646|401872|476848|
|P0|155296|126116|167244|189914|
|S0|126361|126195|161256|172883|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-189.575|[-191.296, -186.152]|2.620|-348.007|
|C0/P0|-186.096|[-187.499, -182.690]|2.736|-274.546|
|S0/P0|0.029|[-0.347, 0.284]|0.964|-29.150|

## [Fixture 1](1.csv)

Seed 520301, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17120 KiB. Best conventional A0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|604985|599872|886621|940963|
|C0|640650|621635|874418|981709|
|D0|615195|603552|846834|899595|
|L0|773814|639874|941452|1027266|
|P0|788927|776341|1045806|1177550|
|S0|593398|599784|877128|928310|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|22.569|[22.125, 23.372]|0.810|-11.793|
|C0/A0|-3.947|[-4.744, -2.713]|0.986|-58.609|
|S0/A0|0.279|[-1.002, 1.603]|0.989|-54.828|

## [Fixture 2](2.csv)

Seed 520302, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16204 KiB. Best conventional A0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|243144|136461|203795|216105|
|C0|614310|382745|571668|640231|
|D0|667138|395445|592903|656574|
|L0|742288|368910|531970|620205|
|P0|222018|138735|192918|217561|
|S0|219919|133575|192707|219623|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-189.658|[-192.795, -185.342]|3.073|-332.974|
|C0/A0|-175.514|[-178.544, -171.999]|2.805|-366.711|
|S0/A0|0.041|[-0.178, 0.407]|0.946|-31.719|

## [Fixture 3](3.csv)

Seed 520303, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17388 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|668397|626846|908626|1008483|
|C0|668918|635748|950336|1052627|
|D0|783366|622397|855029|1001213|
|L0|762623|652244|971010|1049584|
|P0|848208|795249|1169896|1227525|
|S0|649963|625509|891376|928719|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|22.272|[21.133, 23.021]|0.731|-5.956|
|C0/D0|-3.041|[-4.242, -1.147]|1.111|-108.634|
|S0/D0|-0.620|[-1.648, 1.048]|1.043|-58.528|
