#pragma once

#include "core/Roster.h"
#include "core/combat/Fighter.h"
#include "core/combat/Random.h"
#include "infra/TextureCache.h"
#include "ui/FighterAnimations.h"

#include <SDL3/SDL.h>

#include <array>
#include <vector>

namespace wf::ui {

// Dibuja un luchador. Precarga en el constructor todas las texturas de su personaje y lleva el estado
// de presentación (pose de golpe, retraso de la victoria) de FighterAnimations.
class FighterSprite {
public:
    FighterSprite(infra::TextureCache& textures, core::CharacterId id, core::RandomSource random);

    // Una vez por tick, después de actualizar el combate (ver FighterPresentation::update).
    void update(double dt, const core::Fighter& self, const core::Fighter& opponent,
                bool matchDecidedByKnockOut);

    // Dibuja el cuadro actual del luchador. `cameraX` se resta a la posición del escenario.
    void draw(SDL_Renderer& renderer, const core::Fighter& fighter, double cameraX) const;

    // Dibuja un cuadro cualquiera con los pies en (x, feetY) y un factor de escala de pantalla.
    // Sirve a la escena de hoja de sprites (dev).
    void drawFrame(SDL_Renderer& renderer, SpriteFrame frame, double x, double feetY,
                   core::Facing facing, double scale = 1.0) const;

private:
    [[nodiscard]] SDL_Texture* texture(SpriteFrame frame) const;

    core::CharacterId id_;
    const FighterArt& art_;
    FighterPresentation presentation_;
    // Mismo orden que FighterArt::frames: textures_[clip][índice].
    std::array<std::vector<SDL_Texture*>, kClipCount> textures_;
};

}  // namespace wf::ui
