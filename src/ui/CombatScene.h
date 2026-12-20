#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Match.h"
#include "ui/CombatStage.h"
#include "ui/FighterSprite.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

namespace wf::ui {

// Escena de combate (slices 2 y 3): corre un core::Match y dibuja el escenario con parallax (uno de los
// dos del legado, sorteado 50/50), la cámara que sigue a los luchadores, los luchadores y los
// indicadores P1/P2. Todavía no hay HUD (slice 4).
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
    CombatStage stage_;
    core::Match match_;
    FighterSprite sprite1_;
    FighterSprite sprite2_;
    core::InputTracker tracker1_;
    core::InputTracker tracker2_;
    bool confirm_ = false;  // flanco de "confirmar" recibido desde el último tick
    bool showBoxes_ = false;
};

}  // namespace wf::ui
