# DREM+112 pilot

Time savings are paired percentages. Positive favors versioned full blocks. Intervals are paired 95% bootstrap intervals. Rows sum the matched short and long fixtures per seed-round.

|Family|Control|Control ns|V1024 ns|V vs control [CI]|p95 ratio|V vs B1024 [CI]|
|---|---|---:|---:|---:|---:|---:|
|small|M|515257.5|637003.0|-23.64 [-24.98, -21.82]|1.286|8.02 [7.18, 8.82]|
|large|M|958479.5|1198530.0|-25.17 [-26.70, -24.17]|1.238|4.06 [3.19, 5.20]|

## Cache and observation counters

Per fixture, totals over four traces. Miss columns include first fills. J/4 uses the known visit count. C and J times are median probe ns.

|Raw|Seed|Family|Order|V32 misses|V128 misses|V1024 misses|True blocks|C|J/4|C ns|J ns|
|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|
|[00](00.csv)|712001|small|short|256|256|256|256|256|233.0|13723|20816|
|[01](01.csv)|712001|small|long|1024|256|256|256|256|233.0|13576|20999|
|[02](02.csv)|712001|large|short|768|768|768|768|776|721.0|39216|22333|
|[03](03.csv)|712001|large|long|3072|2304|768|768|776|721.0|38789|21871|
|[04](04.csv)|712002|small|short|256|256|256|256|256|249.0|13738|20521|
|[05](05.csv)|712002|small|long|1024|256|256|256|256|249.0|13701|20727|
|[06](06.csv)|712002|large|short|768|768|768|768|792|625.0|39687|22114|
|[07](07.csv)|712002|large|long|3072|2304|768|768|792|625.0|39431|22643|

## Effect of reusing the inverse

Ranges across fixture-level paired median gains. Build time includes table allocation and initialization. Each V/B comparison has identical capacity.

|Capacity|Build savings %|Whole trial savings %|
|---:|---:|---:|
|32|46.66 to 47.14|1.71 to 8.13|
|128|46.05 to 46.54|2.70 to 8.36|
|1024|38.17 to 40.24|3.40 to 8.22|
