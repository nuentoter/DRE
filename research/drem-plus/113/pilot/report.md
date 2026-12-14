# DREM+113 pilot

Positive percentages favor the first method. Brackets show paired 95% bootstrap intervals. The integrated comparison sums four conditions per seed and round before taking medians.

|Family|Control|Control ns|L ns|L savings % [CI]|p95 ratio|
|---|---|---:|---:|---:|---:|
|even|M|940746.0|1234149.0|-31.07 [-31.70, -30.38]|1.302|

## Matched contrasts

Medians of fixture-level paired gains across seeds and families. Lanes count distinct requested cells per logical block. Each block is visited twice.

|Lanes|Slots used|R vs L %|H vs L %|V vs H %|J vs V %|V vs B %|J vs I %|Y vs X %|
|---:|---:|---:|---:|---:|---:|---:|---:|---:|
|1|64|23.61|3.17|-10.00|-3.17|8.02|10.20|16.02|
|1|32|37.52|3.91|-5.96|-2.55|6.72|8.77|16.19|
|16|64|7.18|2.96|-9.62|-3.65|8.48|10.01|3.59|
|16|32|12.08|3.99|-6.39|-3.20|7.63|8.95|3.38|

## Individual trials

Evaluation counts sum the mixer calls over four traces. The X/Y permutation changes block membership. It is excluded from the matched translation contrasts.

|Raw|Seed|Family|Lanes|Conflict|Control|Fastest|L vs control % [CI]|R vs L % [CI]|L evals|R evals|Y evals|
|---|---|---|---:|---:|---|---|---:|---:|---:|---:|---:|
|[00](00.csv)|713001|even|1|0|Q|Q|-31.59 [-32.13, -30.83]|23.67 [23.30, 23.96]|4096|256|6736|
|[01](01.csv)|713001|even|1|1|Q|Q|-60.59 [-62.31, -60.07]|37.53 [37.31, 38.54]|8192|512|6640|
|[02](02.csv)|713001|even|16|0|Q|Q|-9.03 [-9.64, -8.89]|7.15 [6.75, 7.95]|4096|4096|123616|
|[03](03.csv)|713001|even|16|1|M|M|-33.88 [-35.01, -33.23]|11.55 [11.11, 12.24]|8192|8192|123360|
|[04](04.csv)|713002|even|1|0|Q|R|-31.08 [-31.50, -30.36]|23.54 [23.31, 23.79]|4096|256|6400|
|[05](05.csv)|713002|even|1|1|Q|Q|-60.97 [-61.49, -59.42]|37.51 [37.06, 37.95]|8192|512|6480|
|[06](06.csv)|713002|even|16|0|Q|Q|-9.66 [-10.15, -8.97]|7.21 [5.66, 7.90]|4096|4096|123568|
|[07](07.csv)|713002|even|16|1|M|M|-34.31 [-34.83, -33.68]|12.61 [11.64, 12.88]|8192|8192|124000|
