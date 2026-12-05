#pragma once

#include "dre/chamber/scene.hpp"

#include <span>

namespace dre::chamber {

enum class CellTraversal { analytic, sampled, bounded };

struct CellSite {
    Vec3 center;
    Vec3 color;
    double inverse_weight_squared;
};

struct CellContact {
    double distance{};
    unsigned owner{}, neighbor{}, queries{};
    bool hit{};
    unsigned rejected{};
};

// The interval is already clipped to the scene. The sites are unique and have positive weights.
CellContact trace_cells(std::span<const CellSite> sites, Vec3 origin, Vec3 ray, double begin, double end,
                        CellTraversal traversal);
double cell_score(const CellSite& site, Vec3 point);

}
