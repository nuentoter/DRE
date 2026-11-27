#pragma once

#include "dre/core.hpp"

#include <cstddef>
#include <iostream>
#include <functional>
#include <stdexcept>
#include <string_view>

namespace dre::research {

struct Options {
    unsigned samples = 31, warmup = 5;
    std::uint32_t seed = 12345;
    std::size_t size = 0;
};

class Random {
    std::uint32_t state;
public:
    explicit Random(std::uint32_t seed) : state(seed) {}
    std::uint32_t next() {
        // Bijective state progression, with a separate output mixer.
        state += 0x9e3779b9u;
        auto x = state;
        x = (x ^ (x >> 16)) * 0x21f0aaadu;
        x = (x ^ (x >> 15)) * 0x735a2d97u;
        return x ^ (x >> 15);
    }
};

inline std::uint64_t hash_word(std::uint64_t hash, std::uint64_t value) {
    return (hash ^ value) * 1099511628211ull;
}

template<class Range>
std::uint64_t checksum(const Range& range) {
    std::uint64_t hash = 14695981039346656037ull;
    for (const auto value : range) hash = hash_word(hash, static_cast<std::uint64_t>(value));
    return hash;
}

struct Validation {
    std::uint64_t control_hash, candidate_hash;
    double control_error = 0, candidate_error = 0;
};

template<class Range>
Validation equal_outputs(const Range& control, const Range& candidate) {
    if (control != candidate) throw std::runtime_error("paired outputs differ");
    const auto hash = checksum(control);
    return {hash, hash};
}

struct Case {
    std::string_view id, scenario, control, candidate;
    std::size_t work, control_bytes, candidate_bytes;
    Clock::time_point setup_start;
};

inline double nanoseconds(Clock::duration elapsed) {
    return std::chrono::duration<double, std::nano>(elapsed).count();
}

using PairObserver = std::function<void(const Case&, double, double)>;

class Microscope {
    Hardware machine = hardware();
    std::string system;
    std::ostream& output;
    PairObserver observe;
    void row(const Case& test, std::string_view variant, std::size_t bytes, double setup_ns,
             const std::vector<double>& times, std::uint64_t checksum, double max_error);
public:
    const Options options;
    Microscope(std::ostream& output, Options options, PairObserver observer = {});
    void unavailable(std::string_view id, std::string_view reason);

    template<class Control, class Candidate, class Validate>
    void pair(const Case& test, Control control, Candidate candidate, Validate validate) {
        const auto setup_ns = nanoseconds(Clock::now() - test.setup_start);
        std::vector<double> control_times, candidate_times;
        control_times.reserve(options.samples);
        candidate_times.reserve(options.samples);
        std::uint64_t control_hash = 0, candidate_hash = 0;
        double control_error = 0, candidate_error = 0;
        const auto measure = [](auto& run, unsigned pass) {
            const auto start = Clock::now();
            run(pass);
            return nanoseconds(Clock::now() - start);
        };
        for (unsigned pass = 0; pass < options.warmup + options.samples; ++pass) {
            double a, b;
            if (pass % 2 == 0) {
                a = measure(control, pass);
                b = measure(candidate, pass);
            } else {
                b = measure(candidate, pass);
                a = measure(control, pass);
            }
            const auto result = validate();
            if (pass < options.warmup) continue;
            control_times.push_back(a);
            candidate_times.push_back(b);
            control_hash = hash_word(control_hash, result.control_hash);
            candidate_hash = hash_word(candidate_hash, result.candidate_hash);
            if (result.control_error > control_error) control_error = result.control_error;
            if (result.candidate_error > candidate_error) candidate_error = result.candidate_error;
        }
        row(test, test.control, test.control_bytes, setup_ns, control_times, control_hash, control_error);
        row(test, test.candidate, test.candidate_bytes, setup_ns, candidate_times, candidate_hash, candidate_error);
        if (observe) observe(test, percentile(control_times, .5), percentile(candidate_times, .5));
    }
};

void run(unsigned experiment, Microscope& microscope);
void run_tile_replay(Microscope& microscope);
void run_backdrop_copy(Microscope& microscope);
} // namespace dre::research
