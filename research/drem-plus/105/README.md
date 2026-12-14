# DREM+105 screening

Run `python3 105/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 8](8.csv)

9600 queries, 96 updates, 32774 serialized terrain bytes, peak 13972 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|253006|252838|282308|315481|0.017 [-0.093, 0.248]|1.013|
|C0|361577|363182|380192|393004|-43.456 [-46.598, -41.71]|1.365|
|D0|372736|356936|378951|383742|-41.843 [-44.132, -40.808]|1.36|
|H0|401672|371703|378897|383833|-46.939 [-47.854, -43.527]|1.36|
|P0|284453|252817|278580|284192|0 [0, 0]|1|
|S0|292297|253000|260754|326552|0.08 [-0.19, 0.6]|0.936|

## [Fixture 9](9.csv)

33600 queries, 96 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|775357|646903|823879|827971|0 [0, 0]|1|
|C0|838933|681557|837867|846171|-3.088 [-4.109, -2.396]|1.017|
|D0|832866|665343|828113|834886|-0.449 [-1.336, 1.627]|1.005|
|H0|914157|694308|851265|869076|-6.331 [-7.079, -4.624]|1.033|
|P0|915188|722660|916492|935998|-10.598 [-13.609, -8.011]|1.112|
|S0|817838|657713|807555|824798|0.141 [-0.309, 1.377]|0.98|

## [Fixture 3](3.csv)

98304 queries, 12288 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1026975|1025477|1103191|1185339|0 [0, 0]|1|
|C0|1428061|1071791|1152220|1233544|-3.78 [-4.991, -3.148]|1.044|
|D0|1069209|1030122|1102030|1108038|0.102 [-0.767, 0.848]|0.999|
|H0|1259184|1133245|1490156|1544779|-10.723 [-11.953, -9.598]|1.351|
|P0|1900366|1642261|1917386|2151814|-61.018 [-61.823, -60.135]|1.738|
|S0|1027550|1040085|1353937|1400890|-2.215 [-7.023, -0.109]|1.227|
