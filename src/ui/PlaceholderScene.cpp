#include "ui/PlaceholderScene.h"

#include "infra/SdlContext.h"
#include "ui/Backdrop.h"
#include "ui/MenuScene.h"

#include <memory>

using namespace std;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(SdlContext::kLogicalHeight);

}  // namespace

PlaceholderScene::PlaceholderScene(SceneContext context, const string& title, const string& subtitle)
    : context_(context),
      background_(context.textures.get("Fondo degradado.png")),
      title_(context.fonts.get(kFont, 48.0F), title),
      subtitle_(context.fonts.get(kFont, 36.0F), subtitle),
      soon_(context.fonts.get(kFont, 36.0F), "Próximamente"),
      hint_(context.fonts.get(kFont, 24.0F), "ESC para volver") {}

void PlaceholderScene::handleEvent(const SDL_Event& event) {
    const bool backKey = event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat &&
                         event.key.key == SDLK_ESCAPE;
    const bool backButton =
        event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST;
    if (backKey || backButton) {
        context_.scenes.requestChange(make_unique<MenuScene>(context_));
    }
}

void PlaceholderScene::update(double /*dt*/) {}

void PlaceholderScene::render(SDL_Renderer& renderer) {
    drawCoverBackdrop(renderer, *background_);
    title_.draw(renderer, (kScreenW - static_cast<float>(title_.width())) / 2.0F, kScreenH * 0.35F);
    if (subtitle_.width() > 0) {
        subtitle_.draw(renderer, (kScreenW - static_cast<float>(subtitle_.width())) / 2.0F, kScreenH * 0.45F);
    }
    soon_.draw(renderer, (kScreenW - static_cast<float>(soon_.width())) / 2.0F, kScreenH * 0.5F);
    hint_.draw(renderer, (kScreenW - static_cast<float>(hint_.width())) / 2.0F, kScreenH * 0.7F);
}

}  // namespace wf::ui
