# DREM+104 screening

Run `python3 104/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 4](4.csv)

49920 queries, 96 updates, 32774 serialized terrain bytes, peak 13932 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1132023|726499|921862|956860|0 [0, 0]|1|
|C0|953337|836597|1105109|1149226|-13.601 [-16.666, -8.683]|1.199|
|D0|807436|757373|943173|953587|-0.417 [-4.335, 1.819]|1.023|
|H0|1084913|824504|1060213|1074184|-10.286 [-11.042, -8.068]|1.15|
|P0|1110533|964784|1199133|1250287|-29.137 [-35.585, -22.645]|1.301|
|S0|926848|758599|947858|983239|-0.416 [-1.347, 3.09]|1.028|
|W0|1360365|1135601|1389361|1752710|-54.505 [-59.227, -49.389]|1.507|

## [Fixture 10](10.csv)

39168 queries, 3200 updates, 32774 serialized terrain bytes, peak 13948 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|890538|727420|900154|1001739|-2.463 [-4.226, 1.056]|1.065|
|C0|937998|722344|960262|982617|-2.082 [-5.42, -0.211]|1.136|
|D0|1025558|705669|845362|932732|0 [0, 0]|1|
|H0|941814|753882|1023665|1065888|-6.653 [-12.637, -5.077]|1.211|
|P0|1165252|816457|979332|1099701|-15.14 [-17.74, -13.98]|1.158|
|S0|958491|715727|970248|986239|-1.834 [-9.144, 1.115]|1.148|
|W0|1217105|959884|1256255|1325043|-35.462 [-41.502, -33.562]|1.486|
