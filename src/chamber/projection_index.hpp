#pragma once

#include "dre/chamber/reference.hpp"

#include <algorithm>
#include <bit>

namespace dre::chamber {

// Each band stores triangle IDs in original submission order as a bitset.
class ProjectionIndex {
    static constexpr unsigned band = 32;
    std::size_t words = 0;
    std::vector<std::uint64_t> columns, rows;
    std::vector<std::uint32_t> selected;

public:
    void reset(unsigned width, unsigned height, std::size_t triangles) {
        words = (triangles+63)/64;
        columns.assign(((width+band-1)/band)*words,0);
        rows.assign(((height+band-1)/band)*words,0);
        selected.clear();
        selected.reserve(triangles);
    }

    void insert(PixelRegion bounds, std::uint32_t id) {
        if (!bounds.pixels()) return;
        const auto set = [&](auto& bits, unsigned begin, unsigned end) {
            const auto mask = std::uint64_t{1} << (id%64);
            for (auto i = begin/band; i <= (end-1)/band; ++i)
                bits[i*words+id/64] |= mask;
        };
        set(columns,bounds.left,bounds.right);
        set(rows,bounds.top,bounds.bottom);
    }

    std::span<const std::uint32_t> query(PixelRegion region) {
        selected.clear();
        if (!region.pixels()) return selected;
        const auto gather = [&](const auto& axis, std::size_t w, unsigned begin, unsigned end) {
            std::uint64_t result = 0;
            for (auto i = begin/band; i <= (end-1)/band; ++i) result |= axis[i*words+w];
            return result;
        };
        for (std::size_t w = 0; w < words; ++w) {
            auto matches = gather(columns,w,region.left,region.right) &
                           gather(rows,w,region.top,region.bottom);
            while (matches) {
                selected.push_back(static_cast<std::uint32_t>(w*64+std::countr_zero(matches)));
                matches &= matches-1;
            }
        }
        return selected;
    }

    std::size_t payload_bytes() const {
        return (columns.capacity()+rows.capacity())*sizeof(columns[0]) +
               selected.capacity()*sizeof(selected[0]);
    }
};

} // namespace dre::chamber
