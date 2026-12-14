# DREM+100 screening

Run `python3 100/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|2207088|1403087|1573116|1620414|-0.074 [-0.56, 0.73]|0.988|
|C0|1658964|1480642|1667187|1670950|-5.227 [-5.733, -4.97]|1.047|
|D0|1905093|1400736|1591840|1677788|0 [0, 0]|1|
|H0|1835230|1551419|1786001|1861035|-10.18 [-10.922, -9.444]|1.122|
|P0|2414219|2067381|2280051|2289452|-45.803 [-48.005, -43.97]|1.432|
