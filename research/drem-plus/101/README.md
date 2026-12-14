# DREM+101 screening

Run `python3 101/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|189479|148331|155481|155704|0 [0, 0]|1|
|C0|369947|313959|327434|351862|-112.094 [-113.686, -107.327]|2.106|
|D0|472503|309045|327858|363866|-108.478 [-112.717, -107.971]|2.109|
|H0|372548|307100|319688|328504|-107.263 [-107.743, -106.563]|2.056|
|P0|245208|148417|155281|186003|-0.166 [-0.434, 0.612]|0.999|

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1205084|1001684|1361997|1473843|-0.267 [-1.164, 0.058]|1.044|
|C0|1085377|1066895|1497261|1521008|-6.886 [-7.11, -6.507]|1.148|
|D0|1267920|1000357|1304080|1343692|0 [0, 0]|1|
|H0|1526039|1135250|1512744|1533247|-13.29 [-13.851, -12.581]|1.16|
|P0|1609439|1622095|1862376|2200935|-62.227 [-63.24, -61.223]|1.428|
