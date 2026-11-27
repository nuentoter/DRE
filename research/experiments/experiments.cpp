#include "microscope.hpp"
#include "kernels.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numeric>

namespace dre::research {
namespace {

std::size_t size_or(const Microscope& scope, std::size_t fallback) {
    return scope.options.size ? scope.options.size : fallback;
}

std::vector<std::uint32_t> permutation(std::size_t n, Random& random) {
    std::vector<std::uint32_t> result(n);
    std::iota(result.begin(), result.end(), 0u);
    for (auto i = n; i > 1; --i) std::swap(result[i-1], result[random.next() % i]);
    return result;
}

void gen001(Microscope& scope) {
    const auto n = size_or(scope, 32768);
    const std::pair<Arithmetic, std::string_view> operations[] = {
        {Arithmetic::add, "add"}, {Arithmetic::multiply, "multiply"}, {Arithmetic::divide, "divide"}
    };
    for (auto [op, label] : operations) {
        const auto start = Clock::now();
        Random random(scope.options.seed);
        std::vector<double> data(n);
        for (auto& value : data) value = 1.0 + (int(random.next() % 17) - 8) / 1048576.0;
        constexpr Lanes initial{1.0, 2.0, 3.0, 4.0};
        Lanes a{}, b{};
        const auto bytes = n * sizeof(double) + sizeof(Lanes);
        scope.pair({"GEN-001", label, "serial_chains", "interleaved_chains", 4*n, bytes, bytes, start},
            [&](unsigned) { a = initial; arithmetic(op, false, a, data.data(), n); },
            [&](unsigned) { b = initial; arithmetic(op, true, b, data.data(), n); },
            [&] {
                std::array<std::uint64_t, 4> bits_a{}, bits_b{};
                for (std::size_t i = 0; i < a.size(); ++i) {
                    if (!std::isfinite(a[i])) throw std::runtime_error("nonfinite arithmetic");
                    bits_a[i] = std::bit_cast<std::uint64_t>(a[i]);
                    bits_b[i] = std::bit_cast<std::uint64_t>(b[i]);
                }
                return equal_outputs(bits_a, bits_b);
            });
    }
}

void gen002(Microscope& scope) {
    const auto start = Clock::now();
    const auto n = size_or(scope, 262147);
    Random random(scope.options.seed);
    std::vector<float> input(n), a(n);
    std::vector<std::int32_t> q(n), b(n);
    for (std::size_t i = 0; i < n; ++i) {
        q[i] = std::int32_t(random.next() % 524289) - 262144;
        input[i] = float(q[i]) / 65536;
    }
    q.front() = -262144;
    input.front() = -4;
    if (n > 1) {
        q.back() = 262144;
        input.back() = 4;
    }
    scope.pair({"GEN-002", "affine", "float32", "q16_16", n, 2*n*sizeof(float), 2*n*sizeof(q[0]), start},
        [&](unsigned) { floating(input.data(), a.data(), n); },
        [&](unsigned) { fixed(q.data(), b.data(), n); },
        [&] {
            Validation result{};
            for (std::size_t i = 0; i < n; ++i) {
                const double reference = double(input[i]) * 1.1 - .25;
                const double ea = std::abs(a[i] - reference);
                const double eb = std::abs(double(b[i])/65536 - reference);
                if (!(ea <= 0.000001 && eb <= 0.000040))
                    throw std::runtime_error("affine error bound exceeded");
                result.control_error = std::max(result.control_error, ea);
                result.candidate_error = std::max(result.candidate_error, eb);
                result.control_hash = hash_word(result.control_hash, std::bit_cast<std::uint32_t>(a[i]));
                result.candidate_hash = hash_word(result.candidate_hash, std::uint32_t(b[i]));
            }
            return result;
        });
}

void gen003(Microscope& scope) {
    const auto one_size = [&](std::size_t n) {
        const auto start = Clock::now();
        Random random(scope.options.seed);
        std::vector<std::uint32_t> data(n), sequential(n);
        for (auto& value : data) value = random.next();
        auto shuffled = permutation(n, random);
        std::iota(sequential.begin(), sequential.end(), 0u);
        const auto expected = std::accumulate(data.begin(), data.end(), std::uint64_t{0});
        std::array<std::uint64_t, 1> a{}, b{};
        const auto bytes = 2*n*sizeof(data[0]);
        scope.pair({"GEN-003", "indexed_read", "sequential_indices", "shuffled_indices", n, bytes, bytes, start},
            [&](unsigned) { a[0] = gather(data.data(), sequential.data(), n); },
            [&](unsigned) { b[0] = gather(data.data(), shuffled.data(), n); },
            [&] {
                if (a[0] != expected) throw std::runtime_error("gather checksum mismatch");
                return equal_outputs(a, b);
            });
    };
    if (scope.options.size) one_size(scope.options.size);
    else for (auto n : {2048, 16384, 262144, 2097152}) one_size(n);
}

void gen004(Microscope& scope) {
    const auto n = size_or(scope, 262147);
    for (const bool predictable : {true, false}) {
        const auto start = Clock::now();
        const auto label = predictable ? "clustered" : "random";
        Random random(scope.options.seed);
        std::vector<std::uint32_t> data(n);
        for (std::size_t i = 0; i < n; ++i) {
            data[i] = random.next();
            if (predictable) data[i] = (data[i] & ~1u) | std::uint32_t(i >= n/2);
        }
        std::array<std::uint64_t, 1> a{}, b{};
        const auto bytes = n*sizeof(data[0]);
        scope.pair({"GEN-004", label, "branch", "mask", n, bytes, bytes, start},
            [&](unsigned) { a[0] = branching(data.data(), n); },
            [&](unsigned) { b[0] = branchless(data.data(), n); },
            [&] { return equal_outputs(a, b); });
    }
}

void gen005(Microscope& scope) {
    const auto start = Clock::now();
    const auto transform = sse2_transform();
    if (!transform) {
        scope.unavailable("GEN-005", "SSE2 unavailable");
        return;
    }
    const auto n = size_or(scope, 262147);
    Random random(scope.options.seed);
    // Offset by one word so vector loads and stores exercise unaligned addresses.
    std::vector<std::uint32_t> data(n+1), a(n+1), b(n+1);
    for (auto& value : data) value = random.next();
    const auto bytes = 2*(n+1)*sizeof(data[0]);
    scope.pair({"GEN-005", "unaligned_transform", "scalar", "sse2", n, bytes, bytes, start},
        [&](unsigned) { scalar(data.data()+1, a.data()+1, n); },
        [&](unsigned) { transform(data.data()+1, b.data()+1, n); },
        [&] {
            if (a.front() || b.front()) throw std::runtime_error("SIMD prefix overwritten");
            return equal_outputs(a, b);
        });
}

void gen006(Microscope& scope) {
    const auto one_size = [&](std::size_t n) {
        const auto start = Clock::now();
        Random random(scope.options.seed);
        std::vector<Point> points(n);
        std::vector<std::uint32_t> x(n), y(n), z(n), w(n), a(n), b(n);
        for (std::size_t i = 0; i < n; ++i) {
            points[i] = {random.next(), random.next(), random.next(), random.next()};
            x[i] = points[i].x; y[i] = points[i].y;
            z[i] = points[i].z; w[i] = points[i].w;
        }
        scope.pair({"GEN-006", "two_of_four_fields", "aos", "soa", n,
                    n*(sizeof(Point)+sizeof(a[0])), 5*n*sizeof(b[0]), start},
            [&](unsigned) { aos(points.data(), a.data(), n); },
            [&](unsigned) { soa(x.data(), y.data(), b.data(), n); },
            [&] { return equal_outputs(a, b); });
    };
    if (scope.options.size) one_size(scope.options.size);
    else for (auto n : {1024, 16384, 1048576}) one_size(n);
}

void gen007(Microscope& scope) {
    const auto n = size_or(scope, 65537);
    for (unsigned percent : {0, 1, 10, 50, 100}) {
        const auto start = Clock::now();
        Random random(scope.options.seed);
        const auto changed = n*percent/100;
        const auto make_dirty = [&] {
            auto order = permutation(n, random);
            return std::vector<std::uint32_t>(order.begin(), order.begin() + changed);
        };
        const auto dirty = make_dirty();
        std::vector<std::uint32_t> state_a(n), a(n), b(n);
        for (auto& value : state_a) value = random.next();
        auto state_b = state_a;
        recompute(state_a.data(), a.data(), n);
        b = a;
        const auto label = "dirty_" + std::to_string(percent) + "pct";
        const auto bytes = (2*n+dirty.capacity())*sizeof(a[0]);
        scope.pair({"GEN-007", label, "full", "incremental", n, bytes, bytes, start},
            [&](unsigned) { recalculate(state_a.data(), a.data(), n, dirty.data(), changed); },
            [&](unsigned) { incremental(state_b.data(), b.data(), dirty.data(), changed); },
            [&] {
                if (state_a != state_b) throw std::runtime_error("incremental state mismatch");
                return equal_outputs(a, b);
            });
    }
}

void gen008(Microscope& scope) {
    const auto n = size_or(scope, 65537);
    for (unsigned percent : {0, 25, 50, 90, 100}) {
        const auto start = Clock::now();
        Random random(scope.options.seed);
        const auto unique = std::max<std::size_t>(1, n - n*percent/100);
        std::vector<std::uint32_t> keys(n), a(n), b(n);
        std::vector<MemoEntry> entries(unique);
        for (std::size_t i = 0; i < n; ++i) keys[i] = std::uint32_t(i % unique);
        for (auto i = n; i > 1; --i) std::swap(keys[i-1], keys[random.next() % i]);
        const auto label = "reuse_" + std::to_string(percent) + "pct";
        const auto bytes = 2*n*sizeof(a[0]);
        scope.pair({"GEN-008", label, "recompute", "memoize", n, bytes,
                    bytes+unique*sizeof(MemoEntry), start},
            [&](unsigned) { recompute(keys.data(), a.data(), n); },
            [&](unsigned pass) { memoize(keys.data(), b.data(), n, entries.data(), pass+1); },
            [&] { return equal_outputs(a, b); });
    }
}

} // namespace

void run(unsigned experiment, Microscope& microscope) {
    constexpr void (*experiments[])(Microscope&) = {
        gen001, gen002, gen003, gen004, gen005, gen006, gen007, gen008
    };
    if (experiment < 1 || experiment > std::size(experiments)) throw std::invalid_argument("experiment");
    experiments[experiment-1](microscope);
}

} // namespace dre::research
