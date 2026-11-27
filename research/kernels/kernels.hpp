#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dre::research {

enum class Arithmetic { add, multiply, divide };
using Lanes = std::array<double, 4>;
void arithmetic(Arithmetic op, bool interleave, Lanes& lanes,
                const double* operands, std::size_t count);

void floating(const float* input, float* output, std::size_t count);
// Q16.16 inputs must represent values in [-4, 4].
void fixed(const std::int32_t* input, std::int32_t* output, std::size_t count);
std::uint64_t gather(const std::uint32_t* data, const std::uint32_t* order, std::size_t count);
std::uint64_t branching(const std::uint32_t* data, std::size_t count);
std::uint64_t branchless(const std::uint32_t* data, std::size_t count);

using Transform = void (*)(const std::uint32_t*, std::uint32_t*, std::size_t);
void scalar(const std::uint32_t* input, std::uint32_t* output, std::size_t count);
Transform sse2_transform();

struct Point { std::uint32_t x, y, z, w; };
void aos(const Point* input, std::uint32_t* output, std::size_t count);
void soa(const std::uint32_t* x, const std::uint32_t* y, std::uint32_t* output, std::size_t count);

std::uint32_t evaluate(std::uint32_t x);
void recalculate(std::uint32_t* state, std::uint32_t* output, std::size_t count,
                 const std::uint32_t* dirty, std::size_t changes);
void incremental(std::uint32_t* state, std::uint32_t* output,
                 const std::uint32_t* dirty, std::size_t changes);

// Dense keys index entries directly. Zero is reserved for invalid entries.
struct MemoEntry { std::uint32_t generation, value; };
void recompute(const std::uint32_t* keys, std::uint32_t* output, std::size_t count);
void memoize(const std::uint32_t* keys, std::uint32_t* output, std::size_t count,
             MemoEntry* entries, std::uint32_t generation);

} // namespace dre::research
