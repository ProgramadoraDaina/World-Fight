#pragma once

#include "core/CharacterSelection.h"
#include "core/combat/FighterInput.h"
#include "core/combat/Match.h"
#include "ui/CombatHud.h"
#include "ui/CombatStage.h"
#include "ui/FighterSprite.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <optional>

namespace wf::ui {

// Escena de combate (slices 2 a 4): corre un core::Match y dibuja el escenario con parallax (uno de los
// dos del legado, sorteado 50/50 salvo que se fuerce con `forcedStage`), la cámara que sigue a los
// luchadores, los luchadores, los indicadores P1/P2 y el HUD (barras de vida, reloj, puntajes, carteles
// de ronda y de fin de combate, pausa).
//   P1: WASD, F patada, Espacio puño   P2: flechas, K patada, I puño   (también gamepads)
//   Enter / START confirman el cartel de fin de ronda y el de fin de combate.
//   ESC / BACK pausan y reanudan (como el legado); en la pausa Enter / START o el botón vuelven al menú.
//   F1 muestra u oculta las cajas de colisión (ayuda de desarrollo).
class CombatScene final : public Scene {
public:
    CombatScene(SceneContext context, core::Matchup matchup, std::optional<StageId> forcedStage = std::nullopt);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    [[nodiscard]] core::HeldActions heldActions(core::Player player) const;
    [[nodiscard]] HudMessage currentMessage() const;
    void primeInputs();
    void togglePause();
    void goBack();
    void finishMatch();
    void drawBoxes(SDL_Renderer& renderer, double cameraX) const;

    SceneContext context_;
    CombatStage stage_;
    core::Match match_;
    FighterSprite sprite1_;
    FighterSprite sprite2_;
    CombatHud hud_;
    core::InputTracker tracker1_;
    core::InputTracker tracker2_;
    bool confirm_ = false;  // flanco de "confirmar" recibido desde el último tick
    bool paused_ = false;
    bool streaksRecorded_ = false;  // el resultado del combate ya se anotó en las rachas
    bool tieBreakRound_ = false;  // la ronda que se juega (o acaba de jugarse) es el desempate
    bool showBoxes_ = false;
};

}  // namespace wf::ui
