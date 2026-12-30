#pragma once
#include "assets/art.h"
#include "simulation/game.h"
#include <vortex/platform/sdl_texture.h>
#include <memory>

namespace tr {
// One SDL thread, lifetime strictly within the renderer and art catalog.
class Scene {
public:
    Scene(const Data&, Art&, SDL_Renderer*);
    ~Scene();
    SDL_Texture* draw(const Game&, Pose, int width, int height, int fov, vortex::presentation::Backend);
    bool device() const;
    unsigned threads() const;
    void reportResidency() const;

private:
    struct View;
    std::unique_ptr<View> view;
};
}
