# 051 — Replay audit
All eleven local runners recovered and executed under RLIMIT_AS 1 GiB, timeout 60 s per runner, single BLAS thread. Gate: inventory 50 IDs, successful execution and archived deterministic output comparison. Results (IDs, wall seconds, peak RSS KiB, archive comparison):

001 10.515 130408 equal
002 3.894 112800 equal
003 1.479 107816 no original JSON
004–008 2.029 149720 equal
009–013 2.378 157392 equal
015–018,020,022 1.525 131344 equal
023–029 1.225 98068 equal
031–038 1.839 97684 equal
039–045 1.546 100372 equal
046–050 1.796 110624 equal
014,019,021,030 2.343 144648 equal

003 replay matches journal counts: 65536 exact, 581635 vs 131072 bytes, phase unique 256/29487/65535/65536. Comparison recursively excludes keys containing ms, seconds, timing, p95, median; this is a coarse filter and may exclude non-timing medians. Same seeds, not independent validation. Original raw archives and replay bundle retained locally, not yet uploaded to GitHub. 051 partial: repository archival and stricter field-specific comparison pending. No Epoch I formal gates closed.
