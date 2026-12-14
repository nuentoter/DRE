# DREM+105 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 105/run.py --out /tmp/drem-new-105`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520500, 10 mixing rounds, 2560 observations, 32775 checkpoint bytes, process peak 16168 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|157916|158363|199251|203593|
|C0|465364|381893|543710|587893|
|D0|435061|384655|455524|540482|
|L0|385711|392127|535040|599199|
|P0|193391|157996|194677|224383|
|S0|157761|158584|208476|231536|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-140.408|[-143.257, -137.586]|2.340|-241.851|
|C0/P0|-137.457|[-138.906, -135.490]|2.793|-343.516|
|S0/P0|-0.106|[-0.377, 0.169]|1.071|-48.362|

## [Fixture 1](1.csv)

Seed 520501, 10 mixing rounds, 5760 observations, 32775 checkpoint bytes, process peak 16300 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|379407|235375|330596|363484|
|C0|617565|423552|563618|632115|
|D0|721220|428494|592512|632127|
|L0|593726|428874|634652|654246|
|P0|376998|234031|327218|359808|
|S0|397763|234677|321140|363690|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-80.217|[-81.481, -77.325]|1.811|-112.465|
|C0/P0|-79.282|[-82.750, -77.863]|1.722|-143.819|
|S0/P0|-0.674|[-1.574, 0.048]|0.981|-38.844|

## [Fixture 2](2.csv)

Seed 520502, 10 mixing rounds, 12800 observations, 32775 checkpoint bytes, process peak 16660 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|671858|388954|493618|563009|
|C0|768736|487755|703770|740313|
|D0|570793|483336|654987|716879|
|L0|734796|500059|672853|774095|
|P0|440648|386687|478266|555797|
|S0|632013|489849|679694|813045|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-25.143|[-27.303, -23.752]|1.370|-66.691|
|C0/P0|-26.624|[-28.200, -25.391]|1.472|-88.618|
|S0/P0|-27.769|[-29.591, -25.560]|1.421|-89.542|

## [Fixture 3](3.csv)

Seed 520503, 10 mixing rounds, 24000 observations, 32775 checkpoint bytes, process peak 16584 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|1224342|602689|873791|918899|
|C0|1363346|613853|835595|920141|
|D0|1299042|596417|848058|954209|
|L0|712927|631965|966407|1023125|
|P0|1117698|636665|908684|982152|
|S0|1100706|602330|853400|884285|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|5.423|[4.441, 6.625]|0.933|-44.202|
|C0/D0|-2.833|[-3.836, -1.572]|0.985|-57.999|
|S0/D0|-0.896|[-1.490, 0.917]|1.006|-51.597|
