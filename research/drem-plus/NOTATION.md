# Epoch V notation registry

[096–099](096/protocol.md) P = (128,128,6,h,k,Q,U) describes a 2D field, six unsigned mixing rounds, empirical low-byte Shannon entropy h, observed symbol count k (redundancy proxy 1−k/N), per-tick observation and update counts Q,U. The constant fixture has h=0. A permutation defeats this structure proxy. C supplies measured machine costs and current table state, E exact unsigned 32-bit output with zero approximation, B extra table bytes (65536) inside the process cap. A narrower representation request is refused. The exact native result remains available.

[100–102](100/protocol.md) F(i)=M(i+seed)+17i mod 256 + r(i), where mod 256 applies only to 17i. M takes the low 16 bits after six iterations of x ← (x XOR floor(x/8192)) × 2654435761 modulo 2^32. Example M(0)=0. For 0≤i<16384 and 0≤r≤65535, subtracting both layers recovers r exactly. Actual fixtures start at ≤255 and add ≤12288. With agent offsets below 16384 all outputs fit uint32. Wire D, version 5, little-endian seed then 16384 little-endian uint16 residuals. This fixed-domain checkpoint excludes the agent ring and indexes. No checksum or arbitrary corruption guarantee.

[103–105](103/protocol.md) D(P,C,E,B) uses the four-bin empirical cost table trained in 097. Example q=256,u=8 maps to slot zero. Deny tables on contract or budget failure. Minimize measured construction-through-verification median among conventional forms, admitting H only under the protocol margin. This estimates maintenance through event frequency, with eager invalidation by write-through on D and disjoint immutable caches C,H. W requires two consecutive recommendations and caps changes at two. A trial table is committed only on success. Fixed policy training excludes inference overhead, measured separately within whole S/W times. No guaranteed future saving or calibrated uncertainty outside training.

[106](106/protocol.md) L₀(x)=x, Lₙ(x)=(x mod 2)+2Lₙ₋₁(floor(x/2)), unsigned residual x, 0≤n≤8. L₂(7)=7 by quotient and remainder, exact by induction. Splitting bits saves no information. [107–110](109/protocol.md) use the same observations through native words, framebuffer or matched simulation. See epoch5/world.cpp. Established constructs only.

## [111](111/protocol.md) — Locality observation

For a permutation π of 0 through 16383, define Bπ(i) = floor(π(i)/16). A sampled pair contributes one iff Bπ(i) = Bπ(j). Sum over eight disjoint pairs per frame and eight frames. For identity π, (14,15) contributes one and (15,16) zero. The count lies in [0,64]. A threshold of 32 proposes block caching only after an economic check. A permutation changes layout, while using its inverse on block fill preserves the logical cell argument exactly. A vote cannot determine the number of distinct blocks across the trace. See [executable definition](111/bench.cpp).

## [112](112/protocol.md) — Coverage and replacement

Given physical block sequence b and capacity c in {32,128,1024}, the direct-mapped slot is b mod c. Fill on empty or different tag, count replacement only when occupied, then set tag to b. For 0,32,0 at capacity 32 the result is three fills and two replacements, despite two distinct blocks. At 1024 slots the same sequence gives two fills and zero replacements. A fresh cache begins each trace. The inverse mapping can survive only equal generations. Reconstructing a mixed value from the inverse is exact when its tag and generation are valid.

For trace seed s define h(b)=(661b+73s) mod 1024. C estimates coverage as eight times the number of distinct h(b) below 128. Multiplication by 661 is invertible modulo 1024. This prevents collisions within the sample but does not ensure a representative sample of every address family. J estimates the number of runs from 64 sampled transitions. Dividing by four uses the fixture's known four runs per block. Neither is an identity transform. See [native implementation](112/bench.cpp).

## [113](113/protocol.md) — Slot-preserving permutations and valid lanes

Write cell x = 16b + j, 0 ≤ b < 1024 and 0 ≤ j < 16. For generation v in {0,1}, H sends b to (b+37+113v) mod 1024 and j to (j+3+4v) mod 16. Subtract those offsets in the respective rings for the inverse. For example, cell 0 maps to 595 in generation 0. The slot is the translated block modulo 64. Two blocks collide after translation exactly when they collided before, because the same offset cancels in their difference.

For I/J an arbitrary permutation of 64 slots acts on b mod 64. Within each slot independently permute the 16 banks, then independently permute the lanes of each block. Each step is bijective and preserves the block conflict relation. Arbitrary cell shuffles X/Y lack this guarantee. See [generator](113/inputs.py) and [native evaluation](113/bench.cpp).

R keeps a 16-bit mask per logical slot. After a tag change the mask is zero. Testing bit j is meaningful only after matching the tag. A miss computes and stores lane j then sets that bit. A second request for the same lane needs no new mixed value until eviction or a changed generator. Residuals and agent offsets remain separate. This is conventional partial validity, no new identity law.

## [114](114/protocol.md) — Controlled first-use spacing

For a group of eight conflict-free blocks and their lane permutations, let d be 1 or 8. Partition the group into batches of d blocks. At each lane rank 0 through 15, emit the next lane of each block in that batch. Thus successive lanes of a block have request indices differing by d. First-to-last span is 15d. For example, d=8 gives span 120 while visiting exactly the same 128 cells as d=1. Spacing is measured in requests, distinct from execution latency. Identity holds pointwise for each trace with its own observation order. The frequency histogram alone does not specify that order. See [generator](114/inputs.py).

E fills every lane at a tag change. V adds the same validity mask used by R but marks all lanes at first fill. R marks each requested lane after computing its mixed value and uses that result immediately. W requires a memory reread after the same store. Each complete conflict-free group ensures all sixteen lanes of each newly installed block are requested before eviction. Mask resets on tag change and immutable per-trace mixer inputs are necessary for equality.
