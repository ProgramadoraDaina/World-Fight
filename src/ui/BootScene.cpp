#include "ui/BootScene.h"

#include "infra/SdlContext.h"
#include "infra/TextureCache.h"

namespace wf::ui {

BootScene::BootScene(infra::TextureCache& textures, SceneControl& scenes)
    : scenes_(scenes), logo_(textures.get("world fight titulo del juego.png")) {}

void BootScene::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
        scenes_.requestQuit();
    }
}

void BootScene::update(double /*dt*/) {}

void BootScene::render(SDL_Renderer& renderer) {
    SDL_SetRenderDrawColor(&renderer, 20, 20, 30, 255);
    SDL_RenderClear(&renderer);

    // Fit the logo inside the logical screen, keeping its aspect ratio, centered.
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(logo_, &w, &h);
    const float scale = 0.9F * static_cast<float>(infra::SdlContext::kLogicalHeight) / h;
    const SDL_FRect dst{
        (static_cast<float>(infra::SdlContext::kLogicalWidth) - w * scale) / 2.0F,
        (static_cast<float>(infra::SdlContext::kLogicalHeight) - h * scale) / 2.0F,
        w * scale,
        h * scale,
    };
    SDL_RenderTexture(&renderer, logo_, nullptr, &dst);
}

}  // namespace wf::ui
