#include "kernels.hpp"

#if defined(__x86_64__)
#include <emmintrin.h>
#endif

namespace dre::research {
namespace {

template<Arithmetic Op>
double step(double value, double operand) {
    if constexpr (Op == Arithmetic::add) return value + operand;
    if constexpr (Op == Arithmetic::multiply) return value * operand;
    return value / operand;
}

template<Arithmetic Op>
void run_arithmetic(bool interleave, Lanes& lanes, const double* operands, std::size_t count) {
    if (interleave) {
        double a = lanes[0], b = lanes[1], c = lanes[2], d = lanes[3];
        for (std::size_t i = 0; i < count; ++i) {
            a = step<Op>(a, operands[i]);
            b = step<Op>(b, operands[i]);
            c = step<Op>(c, operands[i]);
            d = step<Op>(d, operands[i]);
        }
        lanes = {a, b, c, d};
    } else {
        for (auto& lane : lanes) {
            double value = lane;
            for (std::size_t i = 0; i < count; ++i) value = step<Op>(value, operands[i]);
            lane = value;
        }
    }
}

constexpr std::uint32_t delta = 0x9e3779b9u;

#if defined(__x86_64__)
void sse2(const std::uint32_t* input, std::uint32_t* output, std::size_t count) {
    std::size_t i = 0;
    const auto factor = _mm_set1_epi32(0x12345678);
    for (; count - i >= 4; i += 4) {
        const auto value = _mm_loadu_si128(reinterpret_cast<const __m128i_u*>(input + i));
        const auto transformed = _mm_xor_si128(_mm_add_epi32(value, factor), _mm_slli_epi32(value, 7));
        _mm_storeu_si128(reinterpret_cast<__m128i_u*>(output + i), transformed);
    }
    if (i < count) scalar(input + i, output + i, count - i);
}
#endif

} // namespace

void arithmetic(Arithmetic op, bool interleave, Lanes& lanes,
                const double* operands, std::size_t count) {
    switch (op) {
        case Arithmetic::add: return run_arithmetic<Arithmetic::add>(interleave, lanes, operands, count);
        case Arithmetic::multiply: return run_arithmetic<Arithmetic::multiply>(interleave, lanes, operands, count);
        case Arithmetic::divide: return run_arithmetic<Arithmetic::divide>(interleave, lanes, operands, count);
    }
}

void floating(const float* input, float* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) output[i] = input[i] * 1.1f - 0.25f;
}

void fixed(const std::int32_t* input, std::int32_t* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        output[i] = static_cast<std::int32_t>((std::int64_t{input[i]} * 72090) / 65536 - 16384);
}

std::uint64_t gather(const std::uint32_t* data, const std::uint32_t* order, std::size_t count) {
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < count; ++i) sum += data[order[i]];
    return sum;
}

std::uint64_t branching(const std::uint32_t* data, std::size_t count) {
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = data[i];
        if (value & 1u) {
            // Keep a real conditional jump in the control, even under if-conversion.
            asm volatile("" : : "r"(value));
            sum += value >> 1;
        }
    }
    return sum;
}

std::uint64_t branchless(const std::uint32_t* data, std::size_t count) {
    std::uint64_t sum = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const auto value = data[i];
        sum += (value >> 1) & (0u - (value & 1u));
    }
    return sum;
}

void scalar(const std::uint32_t* input, std::uint32_t* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        output[i] = (input[i] + 0x12345678u) ^ (input[i] << 7);
}

Transform sse2_transform() {
#if defined(__x86_64__)
    if (__builtin_cpu_supports("sse2")) return sse2;
#endif
    return nullptr;
}

void aos(const Point* input, std::uint32_t* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) output[i] = input[i].x + 3u * input[i].y;
}

void soa(const std::uint32_t* x, const std::uint32_t* y, std::uint32_t* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) output[i] = x[i] + 3u * y[i];
}

std::uint32_t evaluate(std::uint32_t x) {
    for (unsigned i = 0; i < 12; ++i) {
        x = (x ^ (x >> 13)) * 0x85ebca6bu;
    }
    return x;
}

void recalculate(std::uint32_t* state, std::uint32_t* output, std::size_t count,
                 const std::uint32_t* dirty, std::size_t changes) {
    for (std::size_t i = 0; i < changes; ++i) state[dirty[i]] ^= delta;
    for (std::size_t i = 0; i < count; ++i) output[i] = evaluate(state[i]);
}

void incremental(std::uint32_t* state, std::uint32_t* output,
                 const std::uint32_t* dirty, std::size_t changes) {
    for (std::size_t i = 0; i < changes; ++i) {
        auto& value = state[dirty[i]];
        value ^= delta;
        output[dirty[i]] = evaluate(value);
    }
}

void recompute(const std::uint32_t* keys, std::uint32_t* output, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) output[i] = evaluate(keys[i]);
}

void memoize(const std::uint32_t* keys, std::uint32_t* output, std::size_t count,
             MemoEntry* entries, std::uint32_t generation) {
    for (std::size_t i = 0; i < count; ++i) {
        auto& entry = entries[keys[i]];
        if (entry.generation != generation) entry = {generation, evaluate(keys[i])};
        output[i] = entry.value;
    }
}

} // namespace dre::research
