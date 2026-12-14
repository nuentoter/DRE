# DREM+112 final

Time savings are paired percentages. Positive favors versioned full blocks. Intervals are paired 95% bootstrap intervals. Rows sum the matched short and long fixtures per seed-round.

|Family|Control|Control ns|V1024 ns|V vs control [CI]|p95 ratio|V vs B1024 [CI]|
|---|---|---:|---:|---:|---:|---:|
|stride|M|839188.0|1082227.0|-29.07 [-29.93, -28.41]|1.316|3.59 [2.94, 4.01]|
|banks|M|1070948.5|1377976.5|-26.73 [-30.96, -24.49]|1.276|3.71 [2.87, 4.22]|

## Cache and observation counters

Per fixture, totals over four traces. Miss columns include first fills. J/4 uses the known visit count. C and J times are median probe ns.

|Raw|Seed|Family|Order|V32 misses|V128 misses|V1024 misses|True blocks|C|J/4|C ns|J ns|
|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
|[00](00.csv)|712101|stride|short|640|640|640|640|632|661.0|35822|21730|
|[01](01.csv)|712101|stride|long|2560|1408|640|640|632|661.0|37717|22326|
|[02](02.csv)|712101|banks|short|896|896|896|896|920|729.0|46099|21982|
|[03](03.csv)|712101|banks|long|3584|3584|896|896|920|729.0|45164|22017|
|[04](04.csv)|712102|stride|short|640|640|640|640|632|601.0|36051|22736|
|[05](05.csv)|712102|stride|long|2560|1408|640|640|632|601.0|37144|22299|
|[06](06.csv)|712102|banks|short|896|896|896|896|888|841.0|46231|21653|
|[07](07.csv)|712102|banks|long|3584|3584|896|896|888|841.0|45360|22034|
|[08](08.csv)|712103|stride|short|640|640|640|640|640|521.0|36191|22354|
|[09](09.csv)|712103|stride|long|2560|1408|640|640|640|521.0|37348|22875|
|[10](10.csv)|712103|banks|short|896|896|896|896|912|813.0|45856|21624|
|[11](11.csv)|712103|banks|long|3584|3584|896|896|912|813.0|45654|22312|
|[12](12.csv)|712104|stride|short|640|640|640|640|640|681.0|36437|22562|
|[13](13.csv)|712104|stride|long|2560|1408|640|640|640|681.0|37196|22922|
|[14](14.csv)|712104|banks|short|896|896|896|896|888|841.0|46777|22611|
|[15](15.csv)|712104|banks|long|3584|3584|896|896|888|841.0|45120|22511|

## Effect of reusing the inverse

Ranges across fixture-level paired median gains. Build time includes table allocation and initialization. Each V/B comparison has identical capacity.

|Capacity|Build savings %|Whole trial savings %|
|---:|---:|---:|
|32|46.73 to 47.71|1.72 to 4.84|
|128|45.53 to 46.89|2.19 to 4.13|
|1024|38.30 to 39.77|2.90 to 3.96|
