# DREM+107 screening

Run `python3 107/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1332365|837001|1209456|1438098|0 [0, 0]|1|
|B0|1305534|1336124|1848519|1946538|-56.978 [-61.304, -48.448]|1.528|
|C0|899314|852664|1022918|1100101|-0.083 [-4.59, 10.953]|0.846|
|D0|826228|845786|1320771|1401246|-1.428 [-9.112, 4.177]|1.092|
|H0|1058884|926322|1340109|1664464|-11.07 [-17.254, -6.151]|1.108|
|P0|1744259|1353416|1537067|1767889|-61.662 [-67.411, -36.818]|1.271|
|S0|1193905|811489|1129652|1474985|3.107 [-0.639, 7.453]|0.934|
