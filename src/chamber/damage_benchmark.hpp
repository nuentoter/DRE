#pragma once

#include "driver.hpp"

namespace dre::chamber {
void benchmark_regions(const Options& options, const Scene& scene, Reference& renderer);
void benchmark_damage(const Options& options, const Scene& scene, Reference& renderer);
}
