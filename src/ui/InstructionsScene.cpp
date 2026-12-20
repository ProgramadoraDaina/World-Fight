#include "ui/InstructionsScene.h"

#include "infra/SdlContext.h"
#include "ui/Backdrop.h"
#include "ui/MenuScene.h"

#include <memory>
#include <string>
#include <utility>

using namespace std;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr const char* kFont = "fonts/arcade.ttf";
constexpr float kScreenW = static_cast<float>(SdlContext::kLogicalWidth);
constexpr float kScreenH = static_cast<float>(SdlContext::kLogicalHeight);

// Como en la pantalla legada, cada número de abajo se expresa en píxeles de la imagen de fondo y
// se multiplica por `scale_` (ancho lógico / ancho del fondo) al construir.
constexpr float kLogoScale = 0.1859F;
constexpr float kLogoX = 20.0F;
constexpr float kLogoY = 10.0F;

constexpr SDL_Color kWhite{255, 255, 255, 255};
constexpr SDL_Color kButtonColor{212, 43, 43, 255};

float textureWidth(SDL_Texture& texture) {
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(&texture, &w, &h);
    return w;
}

bool contains(const SDL_FRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

}  // namespace

InstructionsScene::InstructionsScene(SceneContext context)
    : context_(context),
      background_(context.textures.get("Fondo degradado.png")),
      logo_(context.textures.get("world fight titulo del juego.png")),
      scale_(kScreenW / textureWidth(*background_)),
      buttonLabel_(context.fonts.get(kFont, 15.0F * scale_), "Go back to menu", kWhite) {
    const float s = scale_;

    float logoW = 0.0F;
    float logoH = 0.0F;
    SDL_GetTextureSize(logo_, &logoW, &logoH);
    logoRect_ = {kLogoX * s, kLogoY * s, logoW * kLogoScale * s, logoH * kLogoScale * s};

    // Títulos (encabezado de la columna derecha).
    addLine(20.0F, "Como jugar", kScreenW - 330.0F * s, 25.0F * s);
    addLine(13.0F, "Movimientos", kScreenW - 305.0F * s, 50.0F * s);
    addLine(16.0F, "Jugador 1 | Jugador 2", kScreenW - 390.0F * s, 70.0F * s);

    // Controles: cada asignación proviene del constructor de Jugador del legado (jugador.cpp:30-46).
    constexpr float kControlsX = 390.0F;
    const char* const controls[] = {
        "Moverse: A D | Izq Der",
        "Saltar: W | Flecha arriba",
        "Agacharse: S | Flecha abajo",
        "Patear: F | K",
        "Golpear: Space | I",
    };
    float y = 100.0F;
    for (const char* text : controls) {
        addLine(12.0F, text, kScreenW - kControlsX * s, y * s);
        y += 20.0F;
    }

    // Selección de personaje (mouse), debajo del bloque de controles.
    addLine(9.0F, "Como seleccionar a los personajes (mouse)", 220.0F * s, 215.0F * s);
    addLine(11.0F, "Click izquierdo | Click derecho", 230.0F * s, 230.0F * s);

    // Reglas.
    // (La posición del legado chocaba con la pista del mouse a 1280x720, así que va debajo del botón.)
    addLine(10.0F, "El primero en ganar 2 rounds gana el combate!", kScreenW - 600.0F * s,
            kScreenH - 45.0F * s);

    // Botón de volver.
    buttonRect_ = {29.5F * s, kScreenH - 87.0F * s, 245.0F * s, 30.0F * s};
    buttonLabelX_ = buttonRect_.x + (buttonRect_.w - static_cast<float>(buttonLabel_.width())) * 0.5F;
    buttonLabelY_ = buttonRect_.y + (buttonRect_.h - static_cast<float>(buttonLabel_.height())) * 0.5F;
}

void InstructionsScene::addLine(float fontSize, const char* text, float x, float y) {
    lines_.push_back(Line{TextLabel(context_.fonts.get(kFont, fontSize * scale_), text, kWhite), x, y});
}

void InstructionsScene::goBack() {
    context_.scenes.requestChange(make_unique<MenuScene>(context_));
}

void InstructionsScene::handleEvent(const SDL_Event& event) {
    switch (event.type) {
        case SDL_EVENT_KEY_DOWN:
            if (!event.key.repeat && event.key.key == SDLK_ESCAPE) {
                goBack();
            }
            break;
        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (event.button.button == SDL_BUTTON_LEFT && contains(buttonRect_, event.button.x, event.button.y)) {
                goBack();
            }
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST || event.gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
                goBack();
            }
            break;
        default:
            break;
    }
}

void InstructionsScene::update(double /*dt*/) {}

void InstructionsScene::render(SDL_Renderer& renderer) {
    drawCoverBackdrop(renderer, *background_);
    SDL_RenderTexture(&renderer, logo_, nullptr, &logoRect_);
    SDL_SetRenderDrawColor(&renderer, kButtonColor.r, kButtonColor.g, kButtonColor.b, kButtonColor.a);
    SDL_RenderFillRect(&renderer, &buttonRect_);
    for (Line& line : lines_) {
        line.label.draw(renderer, line.x, line.y);
    }
    buttonLabel_.draw(renderer, buttonLabelX_, buttonLabelY_);
}

}  // namespace wf::ui
