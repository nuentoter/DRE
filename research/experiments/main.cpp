#include "microscope.hpp"

#include <charconv>

#ifndef DRE_EXPERIMENT
#define DRE_EXPERIMENT 0
#endif

#ifndef DRE_TILE_REPLAY
#define DRE_TILE_REPLAY 0
#endif

#ifndef DRE_BACKDROP_COPY
#define DRE_BACKDROP_COPY 0
#endif

namespace {
unsigned argument(std::string_view text, unsigned min, unsigned max) {
    unsigned value = 0;
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    if (error != std::errc{} || end != text.data() + text.size() || value < min || value > max)
        throw std::invalid_argument("numeric argument outside supported range");
    return value;
}
}

int main(int argc, char** argv) {
    try {
        dre::research::Options options;
        unsigned experiment = DRE_EXPERIMENT;
        for (int i = 1; i < argc; ++i) {
            const std::string_view name = argv[i];
            if (name == "--help") {
                std::cout << "CSV to stdout. --iterations 1..10000 --warmup 0..10000 --seed 0..4294967295";
                if (DRE_TILE_REPLAY) std::cout << " --size 1..128 (tile edge in pixels)";
                else if (DRE_BACKDROP_COPY) std::cout << " --size 1..1366 (rectangle width, height capped at 768)";
                else {
                    std::cout << " --size 1..4194304";
                    if (!DRE_EXPERIMENT) std::cout << " --experiment 1..8 (default all)";
                }
                std::cout << '\n';
                return 0;
            }
            if (i + 1 == argc) throw std::invalid_argument("missing option value");
            const std::string_view value = argv[++i];
            if (name == "--iterations") options.samples = argument(value, 1, 10000);
            else if (name == "--warmup") options.warmup = argument(value, 0, 10000);
            else if (name == "--size") options.size = argument(value, 1, DRE_TILE_REPLAY ? 128 : DRE_BACKDROP_COPY ? 1366 : 4194304);
            else if (name == "--seed") options.seed = argument(value, 0, UINT32_MAX);
            else if (name == "--experiment" && !DRE_EXPERIMENT && !DRE_TILE_REPLAY && !DRE_BACKDROP_COPY) experiment = argument(value, 1, 8);
            else throw std::invalid_argument("unknown option");
        }
        dre::research::Microscope microscope(std::cout, options);
        if (DRE_TILE_REPLAY) dre::research::run_tile_replay(microscope);
        else if (DRE_BACKDROP_COPY) dre::research::run_backdrop_copy(microscope);
        else if (experiment) dre::research::run(experiment, microscope);
        else for (unsigned id = 1; id <= 8; ++id) dre::research::run(id, microscope);
        std::cout.flush();
        return std::cout ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "Microscope: " << error.what() << '\n';
        return 1;
    }
}
