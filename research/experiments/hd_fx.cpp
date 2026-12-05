#include "dre/core.hpp"
#include "dre/specular.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace {
struct Pixel {
    float u, v, depth;
    unsigned owner;
};

struct Work {
    std::size_t shaded = 0, shared = 0;
};

struct Error {
    double total = 0, edge = 0, temporal = 0;
    float maximum = 0;
    std::size_t edge_pixels = 0;
};

enum class Mode { hd_full, hd_unconditional, hd_adaptive, fx_diffuse, fx_scalar, fx_table };

using namespace dre::specular;

void fixture(std::vector<Pixel>& pixels, unsigned width, unsigned height, unsigned tick, bool effects) {
    const float motion = std::sin(tick*.047f);
    for (unsigned y = 0; y < height; ++y) {
        for (unsigned x = 0; x < width; ++x) {
            const float nx = (2.f*(x+.5f)/width-1);
            const float ny = (2.f*(y+.5f)/height-1);
            Pixel p{nx+motion*.15f,ny,1.f,1};
            if (effects) {
                if (std::abs(ny) > .85f) p.owner = 0;
                else p.owner = std::min(4u,1+4*x/width);
            } else if (ny > .24f+.12f*std::sin(6*p.u)) {
                p.owner = 2;
                p.depth = 1.5f;
            } else if (std::abs(nx-motion*.37f) < .17f && std::abs(ny) < .69f) {
                p.owner = std::abs(ny+.25f) < .012f ? 4 : 3;
                p.depth = 2.f;
                p.u *= 8.f;
            } else if (ny < -.72f && std::abs(nx) > .63f) {
                p.owner = 0;
                p.depth = 0;
            }
            pixels[std::size_t(y)*width+x] = p;
        }
    }
}

float texture(Pixel p) {
    if (p.owner == 0) return .04f;
    if (p.owner == 4) return .95f;
    const float scale = p.owner == 3 ? 28.f : 7.f;
    return .42f+.18f*std::sin(scale*p.u+1.7f*std::cos(6*p.v))+
                 .12f*std::cos(scale*p.v+2.4f*p.u);
}

bool compatible(Pixel a, Pixel b, float tolerance) {
    return a.owner == b.owner && a.depth == b.depth &&
        std::abs(a.u-b.u) <= tolerance && std::abs(a.v-b.v) <= tolerance;
}

Work shade_hd(const std::vector<Pixel>& pixels, std::vector<float>& output,
              unsigned width, unsigned height, Mode mode, float tolerance) {
    Work work;
    if (mode == Mode::hd_full) {
        for (std::size_t i = 0; i < pixels.size(); ++i) output[i] = texture(pixels[i]);
        return {pixels.size(),0};
    }
    for (unsigned y = 0; y < height; y += 2) {
        for (unsigned x = 0; x < width; x += 2) {
            const auto origin = std::size_t(y)*width+x;
            const auto& p = pixels[origin];
            const bool complete = x+1 < width && y+1 < height;
            const bool eligible = complete && (mode == Mode::hd_unconditional ||
                (p.owner != 3 && p.owner != 4 && compatible(p,pixels[origin+1],tolerance) &&
                 compatible(p,pixels[origin+width],tolerance) &&
                 compatible(p,pixels[origin+width+1],tolerance)));
            if (eligible) {
                const float value = texture(p);
                output[origin] = output[origin+1] = output[origin+width] = output[origin+width+1] = value;
                ++work.shared;
                ++work.shaded;
            } else {
                for (unsigned dy = 0; dy < 2 && y+dy < height; ++dy) {
                    for (unsigned dx = 0; dx < 2 && x+dx < width; ++dx) {
                        const auto i = origin+std::size_t(dy)*width+dx;
                        output[i] = texture(pixels[i]);
                        ++work.shaded;
                    }
                }
            }
        }
    }
    return work;
}

Work shade_fx(const std::vector<Pixel>& pixels, std::vector<float>& output, Mode mode,
              const HighlightTable& table) {
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        const auto p = pixels[i];
        if (!p.owner) {
            output[i] = .04f;
            continue;
        }
        const auto material = p.owner-1;
        const float local_x = 4*(p.u+1)-2*float(material)-1;
        const float n_dot_h = std::clamp(1-.18f*(local_x*local_x+p.v*p.v),0.f,1.f);
        const float n_dot_l = std::clamp(.62f+.25f*p.v,.1f,1.f);
        const float n_dot_v = std::clamp(.65f-.61f*p.v,.07f,1.f);
        const float diffuse = .17f*n_dot_l;
        if (mode == Mode::fx_diffuse) {
            output[i] = diffuse;
            continue;
        }
        const float rough = roughness[material], alpha = rough*rough;
        const float g = geometry(n_dot_l,alpha*alpha)*geometry(n_dot_v,alpha*alpha);
        const float fresnel = .04f+.96f*std::pow(.18f+.17f*p.v,5.f);
        const float d = mode == Mode::fx_table ? lookup(table,material,n_dot_h) : distribution(n_dot_h,rough);
        output[i] = diffuse+g*fresnel*d/(4*n_dot_v);
    }
    return {pixels.size(),0};
}

void compare(const std::vector<Pixel>& pixels, unsigned width, const std::vector<float>& actual,
             const std::vector<float>& expected, std::vector<float>& previous, Error& error, bool temporal, bool protect_detail) {
    for (std::size_t i = 0; i < pixels.size(); ++i) {
        if (!std::isfinite(actual[i])) throw std::runtime_error("non-finite output sample");
        const float difference = actual[i]-expected[i];
        if (protect_detail && (pixels[i].owner == 3 || pixels[i].owner == 4) && difference != 0)
            throw std::runtime_error("adaptive shading changed a protected material");
        const float absolute = std::abs(difference);
        error.maximum = std::max(error.maximum,absolute);
        error.total += absolute;
        if ((i%width && pixels[i-1].owner != pixels[i].owner) ||
            (i >= width && pixels[i-width].owner != pixels[i].owner)) {
            error.edge += absolute;
            ++error.edge_pixels;
        }
        if (temporal) error.temporal += std::abs(difference-previous[i]);
        previous[i] = difference;
    }
}

unsigned number(const char* text, unsigned minimum, unsigned maximum) {
    const std::string_view value(text);
    unsigned n{};
    const auto [end, error] = std::from_chars(value.data(),value.data()+value.size(),n);
    if (error != std::errc{} || end != value.data()+value.size() || n < minimum || n > maximum)
        throw std::invalid_argument("numeric argument outside supported range");
    return n;
}

void run(bool effects, unsigned width, unsigned height, unsigned frames) {
    const auto table = make_table();
    const std::size_t count = std::size_t(width)*height;
    std::vector<Pixel> pixels(count);
    std::vector<float> actual(count), expected(count), previous(count);
    struct Case { Mode mode; const char* name; float tolerance; };
    constexpr Case hd[]{{Mode::hd_full,"full",0},{Mode::hd_unconditional,"unconditional",0},
                        {Mode::hd_adaptive,"adaptive",.001f},{Mode::hd_adaptive,"adaptive",.002f},
                        {Mode::hd_adaptive,"adaptive",.004f}};
    constexpr Case fx[]{{Mode::fx_diffuse,"diffuse",0},{Mode::fx_scalar,"scalar",0},{Mode::fx_table,"table",0}};
    const auto cases = effects ? std::span<const Case>(fx) : std::span<const Case>(hd);
    const auto machine = dre::hardware();
    std::cout << "experiment,mode,tolerance,width,height,frames,warmup,median_ms,p95_ms,p99_ms,"
                 "evaluations,shared_blocks,linear_mae,edge_mae,temporal_mae,max_error,"
                 "kernel_payload_bytes,lookup_bytes,cpu,compiler\n";
    constexpr unsigned warmup = 4;
    for (const auto& test : cases) {
        std::vector<double> times;
        times.reserve(frames);
        Error error;
        Work total;
        const auto shade = [&](Mode mode, std::vector<float>& target) {
            return effects ? shade_fx(pixels,target,mode,table) :
                shade_hd(pixels,target,width,height,mode,test.tolerance);
        };
        for (unsigned tick = 0; tick < warmup; ++tick) {
            fixture(pixels,width,height,tick,effects);
            shade(test.mode,actual);
        }
        for (unsigned tick = 0; tick < frames; ++tick) {
            fixture(pixels,width,height,tick,effects);
            const auto start = dre::Clock::now();
            const auto work = shade(test.mode,actual);
            times.push_back(std::chrono::duration<double,std::milli>(dre::Clock::now()-start).count());
            total.shaded += work.shaded;
            total.shared += work.shared;
            shade(effects ? Mode::fx_scalar : Mode::hd_full,expected);
            compare(pixels,width,actual,expected,previous,error,tick != 0,
                    test.mode == Mode::hd_adaptive);
        }
        const auto lookup_bytes = test.mode == Mode::fx_table ? sizeof(table) : 0;
        if ((test.mode == Mode::hd_full || test.mode == Mode::fx_scalar) && error.maximum != 0)
            throw std::runtime_error("reference comparison failed");
        if (test.mode == Mode::fx_table && error.total == 0)
            throw std::runtime_error("lookup control did not exercise interpolation");
        if (test.mode == Mode::hd_adaptive && test.tolerance == .004f &&
            width >= 641 && height >= 513 && total.shared == 0)
            throw std::runtime_error("eligible workload did not exercise block sharing");
        const auto samples = double(count)*frames;
        std::cout << (effects ? "FX-001" : "HD-001") << ',' << test.name << ',' << test.tolerance
                  << ',' << width << ',' << height << ',' << frames << ',' << warmup
                  << ',' << dre::percentile(times,.5) << ',' << dre::percentile(times,.95)
                  << ',' << dre::percentile(times,.99) << ',' << total.shaded << ',' << total.shared
                  << ',' << error.total/samples << ',' << error.edge/std::max<std::size_t>(1,error.edge_pixels)
                  << ',' << error.temporal/(double(count)*std::max(1u,frames-1)) << ',' << error.maximum
                  << ',' << count*(sizeof(Pixel)+sizeof(float))+lookup_bytes << ',' << lookup_bytes
                  << ',' << std::quoted(machine.cpu) << ',' << std::quoted(__VERSION__) << '\n';
    }
}
}

int main(int argc, char** argv) {
    try {
        if (argc != 5 || (std::string_view(argv[1]) != "hd" && std::string_view(argv[1]) != "fx"))
            throw std::invalid_argument("usage: dre_hd_fx hd|fx WIDTH HEIGHT FRAMES");
        run(std::string_view(argv[1]) == "fx",number(argv[2],8,1920),number(argv[3],8,1080),
            number(argv[4],2,1000));
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
