# DREM+106 screening

Run `python3 106/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1635225|829685|1093924|1314950|0 [0, 0]|1|
|C0|1398336|899669|1318118|1439285|-8.069 [-12.491, -4.225]|1.205|
|D0|1249702|836532|1169867|1181566|-2.491 [-3.47, -0.05]|1.069|
|H0|1367892|933665|1375320|1640752|-13.699 [-16.53, -12.198]|1.257|
|P0|2164021|1354269|1914482|2309065|-66.563 [-71.081, -61.609]|1.75|
|R0|1636071|1069645|1501542|1922236|-30.206 [-33.044, -26.985]|1.373|
|S0|1249030|825562|1031643|1171660|-0.724 [-3.588, 0.966]|0.943|
|T0|1882575|1102497|1447731|1506457|-30.452 [-34.211, -27.607]|1.323|
