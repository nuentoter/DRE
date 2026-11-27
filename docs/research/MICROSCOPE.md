# Computational microscope specification

| Location | Contents |
|---|---|
| `research/experiments/` | Pair definitions, deterministic fixtures, CLI, timing, validation and CSV serialization |
| `research/kernels/` | Standalone function and plain-data kernel interfaces and implementations |
| `docs/research/` | Protocol, mathematical assumptions and decisions |
| `docs/research/results/` | Tagged reference-machine reports and exported measurements |
| `tests/` and CTest | Genesis regression fixtures, experiment validation and CLI boundary checks |

Kernels use explicit buffers, element counts and caller-owned storage. A C++ wrapper can forward those buffers to a C-ABI implementation in C, Zig or assembly. No stable ABI is published. Callers must provide valid extents and disjoint input/output buffers, bound indices by the corresponding buffer, and keep dirty indices unique. Check accumulated sizes before allocation in new drivers.

Run the full suite or a numbered executable from the same Release build. Keep seed, work size, build flags, affinity and system load fixed across repeats. `--size` replaces each case's default element count and is bounded to 4,194,304. Warmup and measured pass limits are each 10,000. The workload generator uses portable unsigned arithmetic and a seeded shuffle with modulo reduction. It is deterministic and has small modulo bias.

The steady clock brackets only each kernel invocation and any explicitly included per-pass state updates. Pair order alternates to reduce systematic ordering bias. Setup, full validation, checksums and CSV formatting are outside kernel timing. Every warmup and measured pass is validated before statistics are published for its case. CSV timings are in nanoseconds per pass, with the median averaging the middle pair for even samples and p95/p99 using nearest rank. `bytes` is the per-variant kernel payload and excludes allocator overhead, the paired variant's private buffers and harness storage. `setup_ns` describes the shared paired setup and appears on both rows. `max_abs_error` is the largest measured-pass error against the affine reference in GEN-002. Exact comparisons report zero. Hashes fold measured output digests in pass order and apply to the actual output representation. Use the executable exit status to detect invalid or incomplete runs. An unavailable implementation yields a status row without timing.

Kernels compile in a separate translation unit with LTO and automatic vectorization disabled for the scalar controls. GEN-005 explicitly uses SSE2 and checks support before dispatch. The scalar transform remains callable without the SSE2 implementation. Floating-point contraction is disabled in research code. Finite deterministic inputs, externally consumed results and full comparisons keep the measured computations observable. Timing includes call and clock overhead, which can dominate a sparse update. The harness does not flush caches, isolate the SMT sibling or correct for timer overhead. Validation touches both outputs and can influence the next pass's cache state. These are single-threaded kernel studies.

## Experiments

All eight compare established techniques. The numbers describe the stated fixtures and build, and carry no novelty claim. See the [reference-machine report](results/GENESIS-M520.md) for results and recommendations.

### GEN-001 · Scalar arithmetic

Independent chains should overlap more execution latency than a serial dependency chain. The control runs four double-precision chains one at a time, and the candidate interleaves the same four chains. Each add, multiply and divide case performs four operations per operand, with the same per-lane order and bitwise comparison. Default input is 32,768 operands near one, each representable exactly in binary. Work is linear and logical storage is one double array plus four accumulators. Division factors are nonzero and bounded. These timings include operand loads, loop overhead and possible compiler scheduling. Normalize by four times the input count for amortized ns/op. An isolated instruction latency or reciprocal throughput estimate would require a separate register-only protocol with disassembly and cycle measurements.

### GEN-002 · Float32 and Q16.16

Test whether a Q16.16 affine transform can beat float32 while keeping absolute error below 0.000040 on exactly representable inputs in [-4, 4]. The float32 control and fixed-point candidate each read and write one word per element. Inputs and outputs use their native representations and are checked against the double-precision formula `1.1*x - 0.25`. The default 262,147-element fixture includes both endpoints.

The Q16.16 coefficient is 72090/65536. Its absolute coefficient error is 0.000006103515625, contributing at most 0.0000244140625 at the input limits. Signed truncation contributes less than 1/65536 and the offset is exact. The product magnitude is bounded by 18,897,960,960, so the multiply uses int64_t and the result fits int32_t after scaling and offset. Changing the input domain or formula requires fresh bounds. Conversion from other representations and fractional division generally have separate costs.

### GEN-003 · Sequential and randomized memory

Shuffling an index stream should cost more as data escapes cache. Both variants perform the same indexed loads and unsigned 64-bit reduction. The reference sums the data directly outside timing. The candidate visits every element once in shuffled order. Defaults use two 32-bit arrays per variant, for 16 KiB, 128 KiB, 2 MiB and 16 MiB of payload. The index array is sequential in both variants. The shuffled traversal has no pointer-chasing dependency, so it can overlap misses. Results depend on prefetching, cache residency and memory-level parallelism.

### GEN-004 · Branching and masking

A mask should reduce the cost of unpredictable conditions. Both kernels sum the upper 31 bits of input words whose low bit is set. The clustered case has two long outcome runs. The random case takes the low bit of each generated word. Both use a default 262,147-word input and exact 64-bit comparison. The control keeps a conditional jump via a compiler barrier with a register input and no memory clobber. Verify the emitted jump in each compiler configuration. The mask performs work on every element, so rare selected values or more expensive selected work may shift the result.

### GEN-005 · Scalar and SSE2

A four-lane SSE2 transform should improve dense integer work. Both kernels compute `(x + 0x12345678) XOR (x << 7)` with modulo-2³² lanes, exact vector comparison, unaligned addresses and a scalar tail. Both use one input and one output word per element. The default 262,147 items leave a three-element tail. Very short or memory-bandwidth-limited cases can erode the benefit. Comparison is against a scalar-only build of the control. Benchmark compiler auto-vectorization separately before inferring gains over a normally optimized application.

### GEN-006 · AoS and SoA

SoA should reduce bytes fetched for a two-field pass. Both layouts store four words per item, write one output word and evaluate `x + 3*y` modulo 2³². The default sizes are 1,024, 16,384 and 1,048,576. Payload is identical. The SoA kernel traverses two input streams and the AoS kernel steps across records containing two inactive fields. Layout conversion, whole-record updates and simultaneous use of all four fields are outside this test and can change the tradeoff.

### GEN-007 · Recalculation and incremental updates

Incremental evaluation should win for sparse dirty lists and can lose when random updates cover most of the array. Both variants start with the same state and persistent outputs. They apply XOR edits at distinct indices and evaluate a twelve-round unsigned integer recurrence. The control reapplies computation to the entire array after the edits. The candidate fuses each edit with recomputation at that index. Default size is 65,537 items. Dirty counts are floor(size × percent / 100) for 0, 1, 10, 50 and 100 percent. Both preserve an input and output word per item and retain the dirty list. Validation compares the complete input state and all results every pass. The same dirty set is used across passes, with values toggling between two states. Time includes consuming the list but excludes identifying dirty items. Missing invalidations, dependencies between items, state eviction and very diffuse changes can alter correctness or cost in a real system.

### GEN-008 · Recalculation and memoization

A dense indexed memo table should help when actual hits amortize lookups and fills. The control evaluates the integer recurrence for each key. The candidate probes a direct-index table with a generation tag and computes on a miss. Each batch advances the generation so all old entries are invalid at the start, with the tag check and fills in the timed kernel. Keys are shuffled and bounded to the table size. Default size is 65,537 accesses, with 0, 25, 50, 90 and approximately 100 percent hits. Each distinct key causes one miss, including the single-key case. The table adds eight bytes per unique key. Exact outputs are verified against recomputation. The driver reserves generation zero and its pass limits prevent wrapping. A general cache must handle generation wrap, additional dependencies, key sparsity, capacity and eviction.
