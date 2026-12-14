# DREM+103 screening

Run `python3 103/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13916 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|181659|148476|187382|189431|-0.024 [-0.74, 0.514]|1.062|
|C0|390409|309677|360952|366906|-109.13 [-110.094, -107.861]|2.045|
|D0|308148|314398|370385|372646|-109.832 [-113.494, -104.911]|2.098|
|H0|306069|310818|364283|369185|-106.705 [-111.122, -104.331]|2.064|
|P0|152364|148313|176515|189775|0 [0, 0]|1|
|S0|150511|148274|182906|191104|-0.103 [-0.572, 0.651]|1.036|

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13920 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1020126|972466|1058845|1060030|-0.413 [-2.027, 0.22]|1.02|
|C0|1191534|1017557|1106601|1122503|-5.157 [-6.111, -4.663]|1.066|
|D0|1251400|967094|1038057|1039339|0 [0, 0]|1|
|H0|1096314|1086849|1156685|1164987|-12.405 [-13.463, -11.723]|1.114|
|P0|1610545|1615998|1715545|1753718|-66.585 [-68.007, -66.005]|1.653|
|S0|968583|963928|1032475|1043261|0.234 [-0.232, 0.598]|0.995|

## [Fixture 2](2.csv)

3072 queries, 12288 updates, 32774 serialized terrain bytes, peak 13924 KiB. Control P0, offline best fixed policy P0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|222577|200635|253101|305585|0.018 [-1.697, 1.662]|0.905|
|C0|468352|373901|473728|546298|-92.168 [-97.716, -90.582]|1.694|
|D0|538167|432744|576208|582444|-108.816 [-115.276, -107.51]|2.061|
|H0|556842|398458|497747|499789|-93.598 [-95.426, -89.29]|1.78|
|P0|241892|196440|279597|304333|0 [0, 0]|1|
|S0|241461|195023|289617|306053|-0.565 [-1.974, 0.508]|1.036|

## [Fixture 3](3.csv)

98304 queries, 12288 updates, 32774 serialized terrain bytes, peak 13928 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1022923|1029384|1330690|1439820|0 [0, 0]|1|
|C0|1052125|1080091|1559929|1562540|-4.276 [-8.523, -2.435]|1.172|
|D0|1277831|1037217|1488384|1494261|-0.065 [-2.328, 0.952]|1.119|
|H0|1145071|1162948|1518443|1611691|-10.783 [-12.777, -10.292]|1.141|
|P0|2016564|1656184|2296070|2331359|-59.918 [-63.498, -59.286]|1.725|
|S0|1025354|1060778|1502196|1553973|-1.151 [-8.258, -0.19]|1.129|
