#pragma once

#include <SDL3/SDL.h>

namespace wf::ui {

class Scene {
public:
    virtual ~Scene() = default;

    virtual void handleEvent(const SDL_Event& event) = 0;
    // Actualización con paso fijo; dt está en segundos.
    virtual void update(double dt) = 0;
    virtual void render(SDL_Renderer& renderer) = 0;
};

}  // namespace wf::ui
