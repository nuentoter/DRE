# DREM+102 screening

Run `python3 102/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|150940|177147|222824|224222|-0.337 [-4.748, 0.556]|0.972|
|C0|308511|378921|452160|462637|-106.503 [-108.827, -104.708]|1.973|
|D0|403810|365005|468069|470031|-107.276 [-109.706, -104.892]|2.042|
|H0|308462|367763|432426|461140|-104.436 [-106.719, -102.681]|1.887|
|P0|150648|174738|229169|233955|0 [0, 0]|1|
|S0|176941|177384|225961|226662|0.14 [-3.396, 0.738]|0.986|

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13916 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1879580|1003251|1142385|1443483|0 [0, 0]|1|
|C0|1631509|1084020|1240261|1616401|-7.299 [-8.541, -6.086]|1.086|
|D0|1237761|1006691|1137994|1401002|-0.128 [-0.71, 0.646]|0.996|
|H0|1457322|1138392|1256342|1307909|-13.47 [-14.489, -12.516]|1.1|
|P0|2159274|1647304|1850982|1905549|-64.367 [-65.395, -63.051]|1.62|
|S0|2213516|1657831|1902713|1937837|-65.049 [-66.475, -62.242]|1.666|
