#pragma once

#include <SDL3/SDL.h>

namespace wf::ui {

class Scene {
public:
    virtual ~Scene() = default;

    virtual void handleEvent(const SDL_Event& event) = 0;
    // Fixed-timestep update; dt is in seconds.
    virtual void update(double dt) = 0;
    virtual void render(SDL_Renderer& renderer) = 0;
};

}  // namespace wf::ui
