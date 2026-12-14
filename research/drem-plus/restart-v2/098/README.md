# DREM+098 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 098/run.py --out /tmp/drem-new-098`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 519700, 1 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16324 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|115716|114596|146144|159090|
|C0|199295|192494|277643|293902|
|D0|201561|196409|258604|314108|
|L0|296147|197738|267954|302448|
|P0|114499|114479|148532|175412|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-70.522|[-71.819, -69.193]|1.741|-159.739|
|C0/P0|-67.343|[-68.480, -64.616]|1.869|-128.808|

## [Fixture 1](1.csv)

Seed 519701, 1 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17224 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|682721|430049|504916|673261|
|C0|835178|463194|540753|736682|
|D0|910380|435794|529492|628188|
|L0|750916|485691|585212|674767|
|P0|586339|380359|446466|619743|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-13.208|[-14.902, -10.998]|1.186|-69.332|
|C0/P0|-21.689|[-22.738, -19.990]|1.211|-108.924|

## [Fixture 2](2.csv)

Seed 519702, 1 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16308 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|121907|121721|145969|190540|
|C0|280752|200509|268874|314718|
|D0|217054|211560|267773|328498|
|L0|236772|206494|266657|310771|
|P0|123736|121582|160149|197686|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-73.293|[-74.828, -71.833]|1.672|-121.201|
|C0/P0|-63.676|[-64.978, -59.816]|1.679|-136.600|

## [Fixture 3](3.csv)

Seed 519703, 1 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17468 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|711744|446260|573967|666534|
|C0|694340|474409|672075|782112|
|D0|714199|453575|657974|707187|
|L0|797815|491181|676234|815913|
|P0|752333|386555|535651|636704|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-15.885|[-18.448, -13.991]|1.228|-80.353|
|C0/P0|-21.450|[-23.403, -19.891]|1.255|-87.765|

## [Fixture 4](4.csv)

Seed 519704, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16272 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|211677|137230|197162|212406|
|C0|601908|383645|529153|591979|
|D0|675141|390914|547735|617019|
|L0|732635|384388|567332|620069|
|P0|210298|137024|194626|211955|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-190.549|[-192.520, -188.237]|2.814|-337.906|
|C0/P0|-186.562|[-189.159, -183.090]|2.719|-299.822|

## [Fixture 5](5.csv)

Seed 519705, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17356 KiB. Best conventional D0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|891910|610028|853690|946992|
|C0|619356|640174|951583|1029728|
|D0|602341|606245|908914|980622|
|L0|698647|658458|943106|1115560|
|P0|791469|784362|1128927|1295491|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|22.404|[21.495, 23.474]|0.805|4.259|
|C0/D0|-4.960|[-5.823, -3.747]|1.047|-61.668|

## [Fixture 6](6.csv)

Seed 519706, 10 mixing rounds, 1024 observations, 32775 checkpoint bytes, process peak 16308 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|321530|140548|202317|207091|
|C0|671645|387854|575676|589471|
|D0|606849|395474|573314|604231|
|L0|656847|388467|524624|587377|
|P0|205905|136386|193471|205286|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-186.129|[-187.595, -182.756]|2.963|-354.740|
|C0/P0|-177.356|[-180.727, -174.067]|2.976|-310.124|

## [Fixture 7](7.csv)

Seed 519707, 10 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 17496 KiB. Best conventional A0, fixed oracle D0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|952561|629043|894365|964346|
|C0|1109979|647377|907158|1041598|
|D0|1038957|631748|918961|965754|
|L0|1121359|670561|989414|1067624|
|P0|1648580|789596|1204989|1223609|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|20.570|[19.553, 21.287]|0.763|-21.261|
|C0/A0|-4.518|[-5.223, -2.829]|1.014|-50.524|
