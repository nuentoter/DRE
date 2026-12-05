#pragma once

#include "dre/cmr/renderer.hpp"

#include <SDL.h>
#include <memory>

namespace dre::chamber {
class CmrLab {
    cmr::Settings settings_;
    cmr::Renderer renderer_;
    std::string_view preset_status_="";
    struct FrameKey {
        cmr::Settings settings;
        Camera camera;
        double time;
        const void* pixels;
        unsigned width, height;
        bool operator==(const FrameKey&) const = default;
    };
    std::optional<FrameKey> frame_;
    cmr::Stats stats_;
    std::vector<std::uint32_t> pixels_;
    std::unique_ptr<SDL_Surface,decltype(&SDL_FreeSurface)> surface_{nullptr,SDL_FreeSurface};
    double phase_time_ = 0;
    double frame_ms_ = 0;
    unsigned page_ = 0, focus_ = 0;
    const unsigned recommended_scale_;
    unsigned scale_;
    unsigned cache_hits_ = 0, cache_total_ = 0;
    Camera camera_=cmr::camera(0);
    bool active_=false, controls_=true, reuse_=true;

    void adjust(unsigned row,int direction);
    void preset(bool write);
public:
    CmrLab(unsigned width,unsigned height) :
        recommended_scale_(std::size_t(width)*height>600000 ? 25 : 50),
        scale_(recommended_scale_) {}
    bool active() const { return active_; }
    bool controls() const { return controls_; }
    Camera& camera() { return camera_; }
    void enter(std::optional<unsigned> scene = {});
    void leave();
    void toggle_controls();
    bool click(int x,int y);
    void key(SDL_Keycode key,int direction);
    bool render(SDL_Surface& source,SDL_Surface& output,double seconds,double frame_ms);
};
} // namespace dre::chamber
