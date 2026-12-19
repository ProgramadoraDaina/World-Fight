#pragma once

#include "ui/Scene.h"
#include "ui/SceneControl.h"

namespace wf::infra {
class TextureCache;
}

namespace wf::ui {

// Placeholder first scene: shows the game logo to prove asset loading works.
class BootScene final : public Scene {
public:
    BootScene(infra::TextureCache& textures, SceneControl& scenes);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    SceneControl& scenes_;
    SDL_Texture* logo_;  // non-owning, owned by the TextureCache
};

}  // namespace wf::ui
