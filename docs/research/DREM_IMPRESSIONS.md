# DRE-Math+ — Discovery impressions

Append an entry after every experiment, including failures. Separate measured observations, interpretations, established mathematics, and genuinely unverified novelty. Explain what surprised us, what changed our thinking, and what to try next. Never describe a proposed result as measured.

## Entry 000 — Before experiments
Our working idea is to encode relationships rather than enumerate objects. Frequency representations are established mathematics; the interesting question is whether a combination of spectral, relational and recursive representations can outperform strong conventional encodings on complex systems. No experimental evidence yet.

## Entry 001 — Resonance Alphabet pilot
Executed 30 fixtures (10 seeds each) on AMD EPYC 9V74 x86-64, Python/NumPy/SciPy, one BLAS thread. Eight continuous-frequency modes fitted from samples, without access to source parameters. Median relative L2 errors (FFT / fit): aligned 1.75e-14 / 1.52e-14; off-grid 0.3475 / 2.43e-14; noise 0.9874 / 0.9863. All 20 structured fixtures met 1e-6; no noise fixtures did. Estimated payload 200 bytes versus 32768 raw and 168 for eight FFT bins. Median off-grid encoding 279 ms versus 0.205 ms FFT. These are modeled payload sizes, not serialized file sizes.

Impression: the choice of mathematical vocabulary matters enormously. A signal that appears complicated in a fixed frequency grid may be simple in a freely positioned basis. The encoder pays to discover that basis. This is known nonlinear sinusoidal fitting, not a novel mathematical discovery. Noise demonstrates the limit. Next investigate binding and whether discovery cost can be amortized. Pilot only: no enforced memory/time budget, independent held-out validation, actual serialization, equal-error full FFT baseline, or target laptop measurements yet. Do not mark formal iteration complete.
