# DREM+099 screening

Run `python3 099/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13908 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|149637|149880|153445|155592|0.028 [-0.104, 0.377]|0.973|
|C0|393967|310531|334275|388685|-108.776 [-109.993, -106.51]|2.12|
|D0|324330|315421|321601|330466|-108.963 [-113.293, -106.139]|2.04|
|H0|307949|306549|337078|338323|-106.526 [-107.491, -104.19]|2.138|
|P0|150835|149118|157642|167500|0 [0, 0]|1|
