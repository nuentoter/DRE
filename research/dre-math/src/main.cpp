#include "dre/experiment.hpp"
#include <charconv>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <string_view>
using namespace dre::experiment;
namespace {
bool parse_dimension(std::string_view input, unsigned &value) {
    const auto end = input.data() + input.size();
    const auto result = std::from_chars(input.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end && value > 0 && value <= 8192;
}
} // namespace
int main(int argc, char **argv) {
    unsigned w = 320, h = 240;
    if (argc != 1 && (argc != 3 || !parse_dimension(argv[1], w) || !parse_dimension(argv[2], h))) {
        std::cerr << "Usage: dre_math_bench [width height] (1 to 8192 each)\n";
        return 1;
    }
    Scene scene;
    scene.rebuild(0);
    Renderer r(w, h);
    std::cout << "engine,width,height,median_ms,p95_ms,p99_ms,queries,frame_bytes,checksum\n";
    for (auto e : {Engine::Pythagorean, Engine::Euclidean}) {
        std::string name = e == Engine::Pythagorean ? "pythagorean" : "euclidean";
        std::vector<double> times;
        const Frame *frame = nullptr;
        std::uint64_t checksum = 0;
        for (int i = -3; i < 15; ++i) {
            auto a = std::chrono::steady_clock::now();
            frame = &r.render(scene, e, 0, false);
            auto b = std::chrono::steady_clock::now();
            std::uint64_t sample_checksum = 0;
            for (auto pixel : frame->pixels)
                sample_checksum = sample_checksum * 31 + pixel;
            if (i != -3 && checksum != sample_checksum) {
                std::cerr << name << " produced inconsistent frames\n";
                return 1;
            }
            checksum = sample_checksum;
            if (i >= 0)
                times.push_back(std::chrono::duration<double, std::milli>(b - a).count());
        }
        std::sort(times.begin(), times.end());
        std::cout << name << ',' << w << ',' << h << ',' << times[7] << ',' << times[14] << ','
                  << times[14] << ',' << r.queries << ',' << frame->pixels.size() * 4 << ','
                  << checksum << '\n';
        std::ofstream f(name + ".ppm", std::ios::binary);
        f << "P6\n" << w << ' ' << h << "\n255\n";
        for (auto p : frame->pixels) {
            char rgb[] = {char((p >> 16) & 255), char((p >> 8) & 255), char(p & 255)};
            f.write(rgb, 3);
        }
        f.close();
        if (!f) {
            std::cerr << "Unable to write " << name << ".ppm\n";
            return 1;
        }
    }
}
