#pragma once
#include <chrono>
#include <cstdint>
#include <string>
#include <span>
#include <vector>
namespace dre {
using Clock = std::chrono::steady_clock;
struct Hardware { unsigned threads; std::string cpu; std::string flags; std::uint64_t ram_bytes; std::string caches; };
Hardware hardware();
double percentile(std::vector<double> samples, double p);
class Framebuffer {
 unsigned width, height;
 std::vector<std::uint32_t> storage;
public:
 std::span<std::uint32_t> pixels() { return storage; }
 Framebuffer(unsigned w, unsigned h);
 Framebuffer(const Framebuffer&) = default;
 Framebuffer& operator=(const Framebuffer&) = delete;
 void pattern(unsigned phase);
};
}
