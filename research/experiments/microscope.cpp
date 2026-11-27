#include "microscope.hpp"

#include <iomanip>
#include <utility>
#include <sys/utsname.h>

#ifndef DRE_BUILD_TYPE
#define DRE_BUILD_TYPE "unknown"
#endif

namespace dre::research {
namespace {
void quoted(std::ostream& out, std::string_view value) {
    out << '"';
    for (const char c : value) {
        if (c == '"') out << '"';
        out << c;
    }
    out << '"';
}
}

Microscope::Microscope(std::ostream& stream, Options config, PairObserver observer)
    : output(stream), observe(std::move(observer)), options(config) {
    utsname info{};
    if (uname(&info) == 0) system = std::string(info.sysname) + " " + info.release + " " + info.machine;
    output << "id,scenario,variant,status,work_items,bytes,setup_ns,samples,warmup,seed,"
              "median_ns,p95_ns,p99_ns,checksum,max_abs_error,cpu,logical_cpus,ram_bytes,"
              "cpu0_caches,cpu_flags,os,compiler,build\n";
}

void Microscope::row(const Case& test, std::string_view variant, std::size_t bytes, double setup_ns,
                     const std::vector<double>& times, std::uint64_t digest, double max_error) {
    output << std::setprecision(12);
    quoted(output, test.id); output << ',';
    quoted(output, test.scenario); output << ',';
    quoted(output, variant);
    output << ",ok," << test.work << ',' << bytes << ',' << setup_ns << ',' << times.size()
           << ',' << options.warmup << ',' << options.seed << ',' << percentile(times, .5)
           << ',' << percentile(times, .95) << ',' << percentile(times, .99) << ','
           << digest << ',' << max_error << ',';
    quoted(output, machine.cpu);
    output << ',' << machine.threads << ',' << machine.ram_bytes << ',';
    quoted(output, machine.caches); output << ',';
    quoted(output, machine.flags); output << ',';
    quoted(output, system); output << ',';
    quoted(output, __VERSION__); output << ',';
    quoted(output, DRE_BUILD_TYPE); output << '\n';
}

void Microscope::unavailable(std::string_view id, std::string_view reason) {
    quoted(output, id); output << ",,,";
    quoted(output, reason);
    output << ",,,,,,,,,,,,,,,,,,,\n";
}
} // namespace dre::research
