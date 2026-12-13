# DRE-Math+ — Discovery impressions

Append an entry after every experiment, including failures. Separate measured observations, interpretations, established mathematics, and genuinely unverified novelty. Explain what surprised us, what changed our thinking, and what to try next. Never describe a proposed result as measured.

## Entry 000 — Before experiments
Our working idea is to encode relationships rather than enumerate objects. Frequency representations are established mathematics; the interesting question is whether a combination of spectral, relational and recursive representations can outperform strong conventional encodings on complex systems. No experimental evidence yet.

## Entry 001 — Resonance Alphabet pilot
Executed 30 fixtures (10 seeds each) on AMD EPYC 9V74 x86-64, Python/NumPy/SciPy, one BLAS thread. Eight continuous-frequency modes fitted from samples, without access to source parameters. Median relative L2 errors (FFT / fit): aligned 1.75e-14 / 1.52e-14; off-grid 0.3475 / 2.43e-14; noise 0.9874 / 0.9863. All 20 structured fixtures met 1e-6; no noise fixtures did. Estimated payload 200 bytes versus 32768 raw and 168 for eight FFT bins. Median off-grid encoding 279 ms versus 0.205 ms FFT. These are modeled payload sizes, not serialized file sizes.

Impression: the choice of mathematical vocabulary matters enormously. A signal that appears complicated in a fixed frequency grid may be simple in a freely positioned basis. The encoder pays to discover that basis. This is known nonlinear sinusoidal fitting, not a novel mathematical discovery. Noise demonstrates the limit. Next investigate binding and whether discovery cost can be amortized. Pilot only: no enforced memory/time budget, independent held-out validation, actual serialization, equal-error full FFT baseline, or target laptop measurements yet. Do not mark formal iteration complete.

## Entry 002 — Harmonic Binding pilot
30 fixtures, 4096 samples, 10 seeds per class, eight modes per operand, NumPy with one OpenBLAS thread in cloud container. Maximum absolute errors grid/offgrid/shared: 2.57e-13 / 2.30e-13 / 2.94e-13. Median resulting mode counts 77 / 128 / 52.5. Median direct evaluation ms 1.058 / 1.042 / 1.019; binding alone 0.261 / 0.253 / 0.233; binding plus expanded evaluation 11.620 / 20.155 / 7.083. All accuracy gates passed, expanded evaluation lost on speed. Pilot only, not full resource or independent validation.

Impression: interacting simple patterns can produce a large expanded expression. Shared frequencies reduce the explosion. Preserve the interaction itself as a factorized expression DAG and expand selectively only when beneficial. This is analogous to established symbolic factorization and lazy evaluation, not a new theorem. The candidate DRE-Math+ contribution would be an adaptive representation policy across spectral and factorized forms. Test that policy later rather than assuming it wins.

## Entry 003 — Prime Resonance Arithmetic pilot
Executed all integers 1..65536 in Python. Exact factor-vector roundtrip 65536/65536; log/exp maximum absolute error 1.1641532182693481e-10; rounded reconstruction 65536/65536. Serialized factor records (one count byte plus three bytes per prime/exponent) total 581635 bytes vs 131072 bytes for uint16 offset n-1, ratio 4.4375. Phase log(n) modulo 2pi quantized to 8/16/24/32 bits gave 256/29487/65535/65536 distinct signatures respectively. Runtime 0.395 s excluding sieve construction. No enforced resource budget or independent validation; no arithmetic speed comparison. Compression gate failed for this codec.

Impression: a frequency can preserve multiplicative structure while obscuring identity when wrapped into a phase. A richer mathematical description is not automatically a smaller one. Consider a dual representation: exact integer or exponent vector for identity, phase for approximate relational queries. Keep exponent form only when repeated multiplicative operations justify conversion and storage. This is established prime factorization and logarithmic arithmetic, not a new theorem or evidence for the Riemann hypothesis. Next: emergent geometry.
