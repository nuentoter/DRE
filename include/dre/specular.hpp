#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

namespace dre::specular {
inline constexpr std::array roughness{.10f,.20f,.40f,.70f};
inline constexpr unsigned table_steps = 2048;
using HighlightTable = std::array<std::array<float,table_steps+1>,roughness.size()>;

inline float distribution(float n_dot_h, float rough) {
    const float alpha = rough*rough;
    const float alpha2 = alpha*alpha;
    const float c2 = n_dot_h*n_dot_h;
    const float denominator = (1-c2)+alpha2*c2;
    return alpha2/(std::numbers::pi_v<float>*denominator*denominator);
}

inline HighlightTable make_table() {
    HighlightTable table{};
    for (unsigned i = 0; i < table.size(); ++i)
        for (unsigned j = 0; j <= table_steps; ++j) {
            const float distance = float(j)/table_steps;
            table[i][j] = distribution(1-distance*distance,roughness[i]);
        }
    return table;
}

inline float lookup(const HighlightTable& table, unsigned material, float half) {
    const float coordinate = std::sqrt(1-half)*table_steps;
    const auto left = std::min(static_cast<unsigned>(coordinate),table_steps-1);
    return std::lerp(table[material][left],table[material][left+1],coordinate-left);
}

inline float geometry(float cosine, float alpha2) {
    return 2*cosine/(cosine+std::sqrt(alpha2+(1-alpha2)*cosine*cosine));
}

} // namespace dre::specular
