# DREM+097 screening

Run `python3 097/run.py` from research/drem-plus. [Protocol](protocol.md), [implementation](../epoch5/world.cpp), [analysis](../replay.py), [environment](environment.json). Round zero precedes 21 measured rounds. Times in ns. Gains are paired median percentages with 95% bootstrap intervals vs the fastest conventional median. Peak RSS in KiB covers the process including reference and launcher high-water effects. Every completed mode checked all observations. See both journals for interpretation.

## [Fixture 0](0.csv)

3072 queries, 96 updates, 32774 serialized terrain bytes, peak 13824 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|193274|177680|212854|225923|0 [0, 0]|1|
|C0|398017|371581|412155|448936|-107.096 [-110.012, -105.653]|1.936|
|D0|447036|370122|405075|418166|-106.038 [-108.308, -105.005]|1.903|
|H0|551068|372460|408355|411715|-108.555 [-110.232, -106.578]|1.918|
|P0|210074|177696|208287|212119|0.145 [-0.638, 0.533]|0.979|

## [Fixture 1](1.csv)

98304 queries, 96 updates, 32774 serialized terrain bytes, peak 13884 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|996689|1006203|1378505|1418123|0 [0, 0]|1|
|C0|1097865|1096361|1575450|1645420|-6.61 [-9.097, -5.824]|1.143|
|D0|1009326|1047562|1332176|1406833|-0.103 [-1.169, 0.425]|0.966|
|H0|1406018|1192519|1750558|1815224|-13.614 [-21.343, -13.089]|1.27|
|P0|1847695|1680296|2161704|2306171|-63.525 [-66.204, -60.944]|1.568|

## [Fixture 2](2.csv)

3072 queries, 12288 updates, 32774 serialized terrain bytes, peak 13900 KiB. Control A0, offline best fixed policy A0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|277747|173857|280783|292390|0 [0, 0]|1|
|C0|492144|341744|528594|564964|-94.437 [-97.736, -92.038]|1.883|
|D0|464669|369434|545150|570449|-108.436 [-111.286, -106.766]|1.942|
|H0|436200|360081|503781|514425|-91.754 [-94.783, -89.454]|1.794|
|P0|224175|180127|277230|299057|0.246 [-4.028, 3.224]|0.987|

## [Fixture 3](3.csv)

98304 queries, 12288 updates, 32774 serialized terrain bytes, peak 13904 KiB. Control D0, offline best fixed policy D0.

|Mode|Cold|Median|p95|p99|Gain [CI]|p95 ratio|
|---|---:|---:|---:|---:|---:|---:|
|A0|1579933|1063041|1202965|1254411|0.249 [-0.454, 0.696]|0.986|
|C0|1797741|1118028|1280429|1319070|-5.541 [-7.625, -4.511]|1.05|
|D0|1256252|1052293|1219499|1279258|0 [0, 0]|1|
|H0|1400319|1169316|1387960|1720119|-10.388 [-11.232, -10.212]|1.138|
|P0|2015839|1675200|1967279|2319887|-56.787 [-59.646, -55.768]|1.613|
