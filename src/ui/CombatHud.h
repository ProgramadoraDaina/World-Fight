#pragma once

#include "infra/FontCache.h"
#include "infra/TextLabel.h"
#include "infra/TextureCache.h"
#include "ui/CombatHudLogic.h"

#include <SDL3/SDL.h>

#include <string>

namespace wf::ui {

// Lo que el HUD necesita saber en cada cuadro (la escena lo arma desde el core::Match).
struct HudState {
    double life1 = core::kMaxLife;
    double life2 = core::kMaxLife;
    int clockSeconds = 0;
    int score1 = 0;
    int score2 = 0;
    HudMessage message;
    bool paused = false;
};

// Dibuja el HUD del combate: etiqueta "Fight!", barras de vida, reloj, puntajes, carteles de fin de
// ronda / combate y menú de pausa. Las etiquetas de texto se renderizan una vez y se reutilizan
// (TextLabel solo vuelve a renderizar si cambia el texto). La lógica sin SDL está en CombatHudLogic.
class CombatHud {
public:
    CombatHud(infra::TextureCache& textures, infra::FontCache& fonts);

    // El legado dibujaba "Fight!" justo después de las capas traseras, debajo de los luchadores.
    void drawFightLabel(SDL_Renderer& renderer, bool tieBreakRound);

    // Todo lo demás, encima de las capas delanteras (lo último que se dibuja).
    void draw(SDL_Renderer& renderer, const HudState& state);

    [[nodiscard]] bool pauseButtonContains(float x, float y) const;
    [[nodiscard]] bool saveButtonContains(float x, float y) const;

private:
    void drawLifeBar(SDL_Renderer& renderer, core::Player player, double life) const;
    void drawOverlay(SDL_Renderer& renderer) const;
    void drawButton(SDL_Renderer& renderer, const LayerRect& rect) const;

    SDL_Texture* barEmpty_;
    SDL_Texture* barFrame_;
    SDL_Texture* barFill_;
    infra::TextLabel fightLabel_;
    infra::TextLabel clockLabel_;
    infra::TextLabel score1Label_;
    infra::TextLabel score2Label_;
    infra::TextLabel roundMessageLabel_;
    infra::TextLabel matchMessageLabel_;
    infra::TextLabel saveLabel_;
    infra::TextLabel pauseLabel_;
};

}  // namespace wf::ui
