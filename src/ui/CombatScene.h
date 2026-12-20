#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Match.h"
#include "ui/FighterSprite.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

namespace wf::ui {

// Escena de combate (slice 2, provisional): corre un core::Match y dibuja a los dos luchadores sobre
// un fondo liso. Todavía no hay escenario, parallax, cámara real ni HUD (slices 3 y 4).
//   P1: WASD, F patada, Espacio puño   P2: flechas, K patada, I puño   (también gamepads)
//   Enter / START confirman el cartel de fin de ronda; ESC / BACK vuelven al menú.
//   F1 muestra u oculta las cajas de colisión (ayuda de desarrollo).
class CombatScene final : public Scene {
public:
    CombatScene(SceneContext context, core::Matchup matchup);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    [[nodiscard]] core::HeldActions heldActions(core::Player player) const;
    void goBack();
    void drawBoxes(SDL_Renderer& renderer, double cameraX) const;

    SceneContext context_;
    core::Match match_;
    FighterSprite sprite1_;
    FighterSprite sprite2_;
    core::InputTracker tracker1_;
    core::InputTracker tracker2_;
    bool confirm_ = false;  // flanco de "confirmar" recibido desde el último tick
    bool showBoxes_ = false;
};

}  // namespace wf::ui
