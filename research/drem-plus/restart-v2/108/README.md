# DREM+108 · Epoch V restart

[Local protocol](protocol.md) · [Methods](../PROTOCOL.md) · [Environment](environment.json) · [Analysis](summary.json)

From restart-v2 run `python3 108/run.py --out /tmp/drem-new-108`. Shared [native source](../bench.cpp) and [Python oracle](../inputs.py). Times in ns. Positive paired gains favor the first mode. Intervals describe rounds on one fixed stream. All recorded trials passed exact comparisons.

## [Fixture 0](0.csv)

Seed 520800, 10 mixing rounds, 18432 observations, 32775 checkpoint bytes, process peak 16596 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|1008883|534614|734328|822049|
|C0|915301|546465|780463|851743|
|D0|858118|530662|733143|814398|
|L0|929066|567362|780494|867036|
|P0|840415|504706|706559|751614|
|S0|891278|535075|726570|803044|
|W0|922477|564839|805098|864799|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-5.655|[-6.833, -3.865]|1.038|-65.296|
|C0/P0|-8.525|[-9.823, -6.634]|1.105|-44.287|
|S0/P0|-5.180|[-6.748, -4.548]|1.028|-38.780|
|W0/P0|-12.206|[-13.263, -10.925]|1.139|-61.471|

## [Fixture 1](1.csv)

Seed 520801, 0 mixing rounds, 32768 observations, 32775 checkpoint bytes, process peak 16176 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|623440|415023|566740|638800|
|C0|682772|458059|639206|712033|
|D0|686044|418729|575152|646338|
|L0|808564|472670|697355|757917|
|P0|595444|377855|527398|591973|
|S0|857212|386514|539818|586980|
|W0|602976|383788|556020|580644|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-9.184|[-10.974, -8.090]|1.091|-38.538|
|C0/P0|-19.828|[-20.604, -18.712]|1.212|-61.742|
|S0/P0|-0.731|[-1.507, 0.106]|1.024|-45.189|
|W0/P0|-0.549|[-1.394, 0.592]|1.054|-37.869|

## [Fixture 2](2.csv)

Seed 520802, 10 mixing rounds, 13315 observations, 32775 checkpoint bytes, process peak 16648 KiB. Best conventional A0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|602770|411996|617252|647441|
|C0|769497|518041|784645|808494|
|D0|775768|523266|763058|796628|
|L0|987083|530499|804650|840068|
|P0|646548|417667|601142|633570|
|S0|764649|518843|753412|918023|
|W0|635932|414873|616600|675605|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-24.598|[-25.831, -22.688]|1.269|-96.504|
|C0/A0|-26.281|[-28.627, -25.063]|1.271|-86.514|
|S0/A0|-23.499|[-25.935, -21.804]|1.221|-73.374|
|W0/P0|-0.484|[-2.359, 0.105]|1.026|-47.393|

## [Fixture 3](3.csv)

Seed 520803, 10 mixing rounds, 20096 observations, 32775 checkpoint bytes, process peak 17076 KiB. Best conventional P0, fixed oracle P0.

|Mode|Cold|Median|p95|p99|
|---|---:|---:|---:|---:|
|A0|582738|565652|708329|827576|
|C0|595338|571263|787736|837325|
|D0|576301|562984|742182|839715|
|L0|627221|586689|879261|931484|
|P0|539580|538613|772770|841866|
|S0|586759|566473|636282|771663|
|W0|619760|544956|704461|794879|

|Pair|Median gain %|95% interval|p95 ratio|Worst gain %|
|---|---:|---:|---:|---:|
|D0/P0|-4.131|[-4.881, -3.090]|0.960|-45.386|
|C0/P0|-5.392|[-6.437, -4.203]|1.019|-57.816|
|S0/P0|-3.748|[-4.888, -2.775]|0.823|-24.123|
|W0/P0|-0.687|[-1.856, 0.191]|0.912|-47.615|
