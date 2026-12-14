# DREM+097 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 097/run.py --out /tmp/drem-new-097`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 519700, 1 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 15104 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|150234|115086|134904|154258|
|D0|308098|196707|243674|282525|
|L0|357601|199800|242240|304603|
|P0|277578|115037|139019|164666|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-70.160|[-71.594, -68.112]|1.753|-129.977|

## [Fixture 1](1.csv)

Seed 519701, 1 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 16528 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|433555|429111|489824|513912|
|D0|418109|428303|510767|631814|
|L0|653260|484093|598236|801899|
|P0|388759|379122|459322|652712|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-13.093|[-14.617, -12.093]|1.112|-50.281|

## [Fixture 2](2.csv)

Seed 519702, 1 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16216 KiB. Best conventional A0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|162862|132248|178552|194150|
|D0|252150|227471|318599|330823|
|L0|234638|221619|329159|366589|
|P0|188144|133165|171389|176717|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-74.681|[-77.022, -71.639]|1.859|-164.762|

## [Fixture 3](3.csv)

Seed 519703, 1 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17352 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|548268|447699|618694|668082|
|D0|452176|442493|581646|668823|
|L0|503740|490627|726945|777624|
|P0|782042|385763|569303|669089|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-14.421|[-15.553, -12.468]|1.022|-62.099|

## [Fixture 4](4.csv)

Seed 519704, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16160 KiB. Best conventional A0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|194614|126518|163571|182373|
|D0|601061|374490|516931|556255|
|L0|681966|370385|454098|518703|
|P0|197716|126702|156972|177399|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-189.821|[-192.634, -188.165]|3.293|-269.828|

## [Fixture 5](5.csv)

Seed 519705, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17284 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|941775|630523|936159|958843|
|D0|1215590|625368|946334|971940|
|L0|1133948|679397|1051838|1098329|
|P0|1332125|802344|1192383|1231755|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|21.301|[20.070, 22.121]|0.794|-9.878|

## [Fixture 6](6.csv)

Seed 519706, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16244 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|222891|144665|204270|219027|
|D0|665360|405543|590931|622098|
|L0|633883|389527|570073|594769|
|P0|319902|144010|204747|227346|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-188.564|[-192.795, -185.721]|2.886|-291.105|

## [Fixture 7](7.csv)

Seed 519707, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17460 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|726304|630363|872765|927471|
|D0|840960|629463|846598|921110|
|L0|1223652|676280|897147|978128|
|P0|949833|781772|1050707|1246940|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|20.464|[19.636, 21.301]|0.806|-1.796|
