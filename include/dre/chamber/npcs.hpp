#pragma once

#include "dre/chamber/scene.hpp"

namespace dre::chamber {

enum class NpcDetail { low, medium, high };

constexpr NpcDetail next_npc_detail(NpcDetail detail) {
    return static_cast<NpcDetail>((static_cast<unsigned>(detail)+1)%3);
}

class NpcCast {
public:
    NpcCast(Room room, std::uint32_t seed, MazeConfig maze = {});
    std::size_t size() const { return actors_.size(); }
    // Appends non-solid render models at the requested tick.
    void emit(Scene& scene, NpcDetail detail, std::uint64_t tick) const;

private:
    enum class Role { king, courtier, guard, citizen, worker, hiker, bird, squirrel, rat, drone };
    struct Actor {
        Role role;
        Vec3 center, travel;
        Color color;
        double scale;
        unsigned period, phase;
    };
    Room room_;
    std::vector<Actor> actors_;
};

} // namespace dre::chamber
