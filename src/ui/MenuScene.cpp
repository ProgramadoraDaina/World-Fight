#include "ui/MenuScene.h"

#include "infra/SdlContext.h"
#include "ui/Backdrop.h"
#include "ui/InstructionsScene.h"
#include "ui/PlaceholderScene.h"
#include "ui/SelectorScene.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <utility>

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(infra::SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(infra::SdlContext::kLogicalHeight);

// El menú legado ubicaba todo en relación con el ancho del escritorio, usando el ancho de la
// imagen de fondo como referencia de diseño. Estos valores son los números del legado en ese espacio.
constexpr float kLogoScale = 0.1859F;
constexpr float kLogoX = 20.0F;
constexpr float kLogoY = 10.0F;
constexpr float kFontSize = 15.0F;
constexpr float kMarginX = 30.0F;
constexpr float kMarginY = 15.0F;
constexpr float kButtonLeft = 0.07F;                  // fracción del ancho de pantalla
constexpr float kButtonRows[] = {0.5F, 0.6F, 0.7F};  // fracciones del alto de pantalla

constexpr SDL_Color kWhite{255, 255, 255, 255};
constexpr SDL_Color kNormal{212, 43, 43, 255};
constexpr SDL_Color kSelected{255, 100, 100, 255};

bool contains(const SDL_FRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

}  // namespace

MenuScene::MenuScene(SceneContext context)
    : context_(context),
      background_(context.textures.get("Fondo degradado.png")),
      logo_(context.textures.get("world fight titulo del juego.png")) {
    float bgW = 0.0F;
    float bgH = 0.0F;
    SDL_GetTextureSize(background_, &bgW, &bgH);
    const float uiScale = kScreenW / bgW;

    float logoW = 0.0F;
    float logoH = 0.0F;
    SDL_GetTextureSize(logo_, &logoW, &logoH);
    logoRect_ = {kLogoX * uiScale, kLogoY * uiScale, logoW * kLogoScale * uiScale,
                 logoH * kLogoScale * uiScale};

    TTF_Font& font = context_.fonts.get(kFont, kFontSize * uiScale);
    const std::pair<Destination, const char*> entries[] = {
        {Destination::Play, "Empezar a Jugar"},
        {Destination::Leaderboard, "Tabla de clasificacion"},
        {Destination::Instructions, "Como jugar / Instrucciones"},
    };
    for (std::size_t i = 0; i < std::size(entries); ++i) {
        infra::TextLabel label(font, entries[i].second, kWhite);
        const float w = static_cast<float>(label.width()) + kMarginX * uiScale;
        const float h = static_cast<float>(label.height()) + kMarginY * uiScale;
        const SDL_FRect rect{kScreenW * kButtonLeft, kScreenH * kButtonRows[i], w, h};
        const float labelX = rect.x + (w - static_cast<float>(label.width())) * 0.5F;
        const float labelY = rect.y + (h - static_cast<float>(label.height())) * 0.5F;
        buttons_.push_back(Button{entries[i].first, std::move(label), rect, labelX, labelY});
    }
}

int MenuScene::buttonAt(float x, float y) const {
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        if (contains(buttons_[i].rect, x, y)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void MenuScene::select(int index) {
    selected_ = std::clamp(index, 0, static_cast<int>(buttons_.size()) - 1);
}

void MenuScene::activate(int index) {
    const std::string title = [&] {
        switch (buttons_[static_cast<std::size_t>(index)].destination) {
            case Destination::Play: return "Empezar a Jugar";
            case Destination::Leaderboard: return "Tabla de clasificacion";
            case Destination::Instructions: return "Como jugar / Instrucciones";
        }
        return "";
    }();
    if (buttons_[static_cast<std::size_t>(index)].destination == Destination::Instructions) {
        context_.scenes.requestChange(std::make_unique<InstructionsScene>(context_));
        return;
    }
    if (buttons_[static_cast<std::size_t>(index)].destination == Destination::Play) {
        context_.scenes.requestChange(std::make_unique<SelectorScene>(context_));
        return;
    }
    // El ranking aún no está portado.
    context_.scenes.requestChange(std::make_unique<PlaceholderScene>(context_, title));
}

void MenuScene::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN: {
            const SDL_Keycode key = event.key.key;
            if (key == SDLK_ESCAPE) {
                context_.scenes.requestQuit();
            } else if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE) {
                if (!event.key.repeat) {
                    activate(selected_);
                }
            } else if (key == SDLK_A || key == SDLK_W || key == SDLK_LEFT || key == SDLK_UP) {
                select(selected_ - 1);
            } else if (key == SDLK_D || key == SDLK_S || key == SDLK_RIGHT || key == SDLK_DOWN) {
                select(selected_ + 1);
            }
            break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
            if (const int hit = buttonAt(event.motion.x, event.motion.y); hit >= 0) {
                select(hit);
            }
            break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            if (event.button.button == SDL_BUTTON_LEFT) {
                if (const int hit = buttonAt(event.button.x, event.button.y); hit >= 0) {
                    select(hit);
                    activate(hit);
                }
            }
            break;
        }
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN: {
            const Uint8 button = event.gbutton.button;
            if (button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_LEFT) {
                select(selected_ - 1);
            } else if (button == SDL_GAMEPAD_BUTTON_DPAD_DOWN ||
                       button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT) {
                select(selected_ + 1);
            } else if (button == SDL_GAMEPAD_BUTTON_SOUTH) {
                activate(selected_);
            }
            break;
        }
        default:
            break;
    }
}

void MenuScene::update(double /*dt*/) {}

void MenuScene::render(SDL_Renderer& renderer) {
    drawCoverBackdrop(renderer, *background_);
    SDL_RenderTexture(&renderer, logo_, nullptr, &logoRect_);
    for (std::size_t i = 0; i < buttons_.size(); ++i) {
        Button& button = buttons_[i];
        const SDL_Color c = static_cast<int>(i) == selected_ ? kSelected : kNormal;
        SDL_SetRenderDrawColor(&renderer, c.r, c.g, c.b, c.a);
        SDL_RenderFillRect(&renderer, &button.rect);
        button.label.draw(renderer, button.labelX, button.labelY);
    }
}

}  // namespace wf::ui
