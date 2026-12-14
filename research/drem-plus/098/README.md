# DREM+098 screening

Run `python3 098/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|175523|149551|187748|188796|0.01 [-0.588, 0.318]|1.031|
|C0|324548|315159|376520|381918|-109.761 [-112.078, -108.248]|2.067|
|D0|372921|309759|357221|367426|-108.594 [-109.284, -106.149]|1.961|
|H0|308363|313441|363615|385888|-106.524 [-111.315, -104.899]|1.996|
|P0|184239|149246|182137|197468|0 [0, 0]|1|

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1345379|1045389|1416931|1488884|-2.042 [-6.418, 0.02]|1.097|
|C0|1613590|1068492|1283920|1677376|-6.381 [-6.831, -5.916]|0.994|
|D0|1289940|1004849|1291269|1463276|0 [0, 0]|1|
|H0|1463634|1216305|1370622|1601720|-13.257 [-16.655, -12.481]|1.061|
|P0|2476310|1679441|2122549|2569334|-65.226 [-70.969, -62.83]|1.644|

## [Fixture 2](2.csv)

3072 queries, 12288 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|208885|190952|210038|231102|0 [0, 0]|1|
|C0|493313|361199|402676|426661|-93.946 [-96.177, -91.456]|1.917|
|D0|454273|382843|446558|461389|-111.038 [-114.205, -108.146]|2.126|
|H0|425790|355864|403433|413181|-91.565 [-96.79, -89.637]|1.921|
|P0|206201|191577|211245|246587|-0.596 [-2.83, -0.055]|1.006|

## [Fixture 3](3.csv)

98304 queries, 12288 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1278736|1061741|1351692|1482991|-0.114 [-1.809, -0.033]|1.014|
|C0|1319247|1125366|1240637|1294314|-5.088 [-5.486, -4.877]|0.931|
|D0|1499602|1058148|1332616|1686791|0 [0, 0]|1|
|H0|1783471|1168269|1362804|1534706|-10.55 [-10.917, -9.204]|1.023|
|P0|2016442|1657037|2081783|2231528|-56.595 [-57.287, -54.289]|1.562|
