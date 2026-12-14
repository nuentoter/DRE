# DREM+108 screening

Run `python3 108/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 4](4.csv)

49920 queries, 96 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|839260|638549|841532|856064|0 [0, 0]|1|
|C0|890297|665685|851196|904009|-6.635 [-7.424, -4.549]|1.011|
|D0|1052255|652018|783673|786725|0.564 [-1.233, 4.01]|0.931|
|H0|1055407|715078|900719|925314|-11.285 [-16.099, -5.6]|1.07|
|P0|999794|876059|1077194|1137829|-34.174 [-37.701, -29.523]|1.28|
|S0|838293|652376|768766|805879|0.825 [-0.427, 4.067]|0.914|
|W0|1147396|860323|1038176|1049535|-32.918 [-38.098, -30.521]|1.234|

## [Fixture 5](5.csv)

384 queries, 96 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|178408|88539|117420|131966|0 [0, 0]|1|
|C0|307273|239701|305076|305158|-169.281 [-170.884, -163.908]|2.598|
|D0|347768|246525|317235|351914|-169.979 [-171.061, -168.889]|2.702|
|H0|349742|239025|311596|330586|-165.828 [-172.331, -165.125]|2.654|
|P0|109729|94285|117209|118286|0.026 [-1.214, 0.483]|0.998|
|S0|115928|92191|124528|129277|-0.595 [-2.485, 0.048]|1.061|
|W0|111989|88297|118184|118942|-0.102 [-0.742, 0.66]|1.007|

## [Fixture 6](6.csv)

3072 queries, 12288 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|251612|192282|250122|253330|0 [0, 0]|1|
|C0|526251|373326|443418|448405|-97.346 [-101.611, -94.696]|1.773|
|D0|516304|413064|472713|474366|-111.858 [-113.36, -110.367]|1.89|
|H0|471522|370168|434703|463805|-92.483 [-97.376, -90.888]|1.738|
|P0|270783|199658|239096|248318|-0.703 [-3.544, 0.199]|0.956|
|S0|239816|192313|221670|227808|-0.128 [-0.676, 0.515]|0.886|
|W0|240232|192828|239373|254611|-0.177 [-0.422, 0.388]|0.957|

## [Fixture 7](7.csv)

33472 queries, 12288 updates, 32774 serialized terrain bytes, peak 13984 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|826940|635406|906422|947405|0 [0, 0]|1|
|C0|852451|659532|810293|823093|-1.024 [-3.857, 1.553]|0.894|
|D0|864579|656647|784836|791479|0.61 [-0.976, 3.408]|0.866|
|H0|848815|662287|808946|1011456|-3.488 [-6.503, -0.613]|0.892|
|P0|925939|712850|985130|1085131|-5.569 [-12.038, -4.107]|1.087|
|S0|867292|686681|826365|856476|-1.553 [-3.562, 1.012]|0.912|
|W0|882100|624082|825666|832658|-4.712 [-5.393, -0.924]|0.911|
