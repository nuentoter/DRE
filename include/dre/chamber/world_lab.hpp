#pragma once

#include "dre/chamber/scene.hpp"

#include <optional>
#include <span>
#include <string_view>

namespace dre::chamber {

enum class LabButton { room_previous, room_next, scenario_previous, scenario_next,
                       experiment_previous, experiment_next, graphics, cmr };

using LabSelections = std::array<std::string_view,3>;

enum class LabGraphic { npcs, npc_detail, mesh, shading, texture, shine,
                        view, scale, pipeline, reuse, relief, tick, four_d, count };
struct LabGraphicControl {
    std::string_view name;
    std::span<const std::string_view> values;
};
using LabGraphicSteps = std::array<unsigned,static_cast<unsigned>(LabGraphic::count)>;
struct LabGraphicHit {
    LabGraphic control;
    unsigned step;
};
std::span<const LabGraphicControl> lab_graphic_controls();
std::optional<LabGraphicHit> aim_lab_graphic(const Camera& camera);

struct LabPreset {
    std::string_view name, summary;
    // Consecutive control steps from Shading through Lab Relief.
    std::array<unsigned,8> steps;
};
std::span<const LabPreset> lab_presets();
std::optional<unsigned> aim_lab_preset(const Camera& camera);

enum class LabRelief : unsigned { low = 3, medium = 6, high = 10 };
Scene make_world_lab(bool portal_open = false, std::size_t* display_start = nullptr,
                     LabRelief relief = LabRelief::high, bool graphics_readout = false);
void set_lab_display(Scene& scene, std::size_t static_surfaces, const LabSelections& selections, bool portal_open,
                     const LabGraphicSteps* graphics = nullptr);
bool near_lab_console(Vec3 position);
std::optional<LabButton> aim_lab_button(const Camera& camera);
bool crosses_lab_portal(Vec3 before, Vec3 after);
Camera cross_lab_wall(Camera lab_pose, const Camera& destination);
void append_lab_portal_display(Scene& lab, std::string_view name, std::span<const std::uint32_t> pixels = {},
                               unsigned width = 0, unsigned height = 0);
void append_lab_destination(Scene& lab, const Scene& destination, const State& arrival);

} // namespace dre::chamber
