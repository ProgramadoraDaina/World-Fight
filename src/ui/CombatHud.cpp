#include "ui/CombatHud.h"

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

SDL_Color toColor(const HudColor& c) { return {c.r, c.g, c.b, c.a}; }

SDL_FRect toFRect(const LayerRect& r) {
    return {static_cast<float>(r.x), static_cast<float>(r.y), static_cast<float>(r.width),
            static_cast<float>(r.height)};
}

SDL_Texture* loadSmooth(TextureCache& textures, const char* path) {
    SDL_Texture* texture = textures.get(path);
    // Interpolación lineal: las barras se escalan a tamaños no enteros (como el resto de las texturas).
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_LINEAR);
    return texture;
}

bool contains(const LayerRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.width && y >= r.y && y < r.y + r.height;
}

// Dibuja una etiqueta centrada en (centerX, centerY) de pantalla.
void drawCentered(SDL_Renderer& renderer, TextLabel& label, double centerX, double centerY) {
    label.draw(renderer, static_cast<float>(centerX - label.width() / 2.0),
               static_cast<float>(centerY - label.height() / 2.0));
}

}  // namespace

CombatHud::CombatHud(TextureCache& textures, FontCache& fonts)
    : barEmpty_(loadSmooth(textures, "Fondo/no_health.png")),
      barFrame_(loadSmooth(textures, "Fondo/Barra de Vida Vacia.png")),
      barFill_(loadSmooth(textures, "Fondo/Linea de Vida.png")),
      fightLabel_(fonts.get(kHudArcadeFont, static_cast<float>(kHudFightFontSize)), kHudFightText,
                  toColor(kHudRed)),
      clockLabel_(fonts.get(kHudClockFont, static_cast<float>(kHudClockFontSize)), clockText(0),
                  toColor(kHudRed)),
      score1Label_(fonts.get(kHudArcadeFont, static_cast<float>(kHudScoreFontSize)), "0", toColor(kHudGray)),
      score2Label_(fonts.get(kHudArcadeFont, static_cast<float>(kHudScoreFontSize)), "0", toColor(kHudGray)),
      roundMessageLabel_(fonts.get(kHudArcadeFont, static_cast<float>(kHudMessageFontSize)), "",
                         toColor(kHudRed)),
      matchMessageLabel_(fonts.get(kHudArcadeFont, static_cast<float>(kHudMessageFontSize)), "",
                         toColor(kHudWhite)),
      saveLabel_(fonts.get(kHudArcadeFont, static_cast<float>(kHudSaveButtonFontSize)), kHudSaveScoreText,
                 toColor(kHudWhite)),
      pauseLabel_(fonts.get(kHudArcadeFont, static_cast<float>(kHudPauseButtonFontSize)), kHudBackToMenuText,
                  toColor(kHudWhite)) {}

void CombatHud::drawFightLabel(SDL_Renderer& renderer, bool tieBreakRound) {
    fightLabel_.setText(topLabelText(tieBreakRound));
    fightLabel_.draw(renderer, static_cast<float>(centeredLeft(fightLabel_.width())),
                     static_cast<float>(kHudFightY));
}

void CombatHud::drawLifeBar(SDL_Renderer& renderer, Player player, double life) const {
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(barEmpty_, &w, &h);
    const SDL_FRect frame = toFRect(lifeBarRect(player, w, h));
    const SDL_FRect fill = toFRect(lifeFillRect(player, w, h, life));
    // Mismo orden que el legado: fondo sin vida, marco y encima la línea de vida.
    SDL_RenderTexture(&renderer, barEmpty_, nullptr, &frame);
    SDL_RenderTexture(&renderer, barFrame_, nullptr, &frame);
    if (fill.w > 0.0F) {
        SDL_RenderTexture(&renderer, barFill_, nullptr, &fill);
    }
}

void CombatHud::drawOverlay(SDL_Renderer& renderer) const {
    SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(&renderer, 0, 0, 0, kHudOverlayAlpha);
    const SDL_FRect screen{0.0F, 0.0F, static_cast<float>(kLogicalWidth), static_cast<float>(kLogicalHeight)};
    SDL_RenderFillRect(&renderer, &screen);
    SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE);
}

void CombatHud::drawButton(SDL_Renderer& renderer, const LayerRect& rect) const {
    SDL_SetRenderDrawColor(&renderer, kHudButton.r, kHudButton.g, kHudButton.b, kHudButton.a);
    const SDL_FRect dest = toFRect(rect);
    SDL_RenderFillRect(&renderer, &dest);
}

void CombatHud::draw(SDL_Renderer& renderer, const HudState& state) {
    // Orden del legado (Combate::Draw): reloj, puntajes, barras de vida, velo y carteles.
    clockLabel_.setText(clockText(state.clockSeconds));
    clockLabel_.draw(renderer, static_cast<float>(centeredLeft(clockLabel_.width())),
                     static_cast<float>(kHudClockY));

    score1Label_.setText(to_string(state.score1));
    score2Label_.setText(to_string(state.score2));
    score1Label_.draw(renderer, static_cast<float>(scoreLeft(Player::One, score1Label_.width())),
                      static_cast<float>(kHudScoreY));
    score2Label_.draw(renderer, static_cast<float>(scoreLeft(Player::Two, score2Label_.width())),
                      static_cast<float>(kHudScoreY));

    drawLifeBar(renderer, Player::One, state.life1);
    drawLifeBar(renderer, Player::Two, state.life2);

    // Un único velo para la pausa y los carteles (en el legado era el mismo rectángulo).
    if (state.paused || state.message.kind != HudMessageKind::None) {
        drawOverlay(renderer);
    }

    if (state.message.kind == HudMessageKind::RoundResult) {
        roundMessageLabel_.setText(state.message.text);
        drawCentered(renderer, roundMessageLabel_, screenCenterX(), screenCenterY());
    } else if (state.message.kind == HudMessageKind::MatchResult) {
        matchMessageLabel_.setText(state.message.text);
        drawCentered(renderer, matchMessageLabel_, screenCenterX(), screenCenterY());
        // En pausa el botón de guardar no responde, así que tampoco se dibuja.
        if (state.message.offersSaveScore && !state.paused) {
            const LayerRect button = saveButtonRect(saveLabel_.width());
            drawButton(renderer, button);
            drawCentered(renderer, saveLabel_, button.x + button.width / 2.0, button.y + button.height / 2.0);
        }
    }

    if (state.paused) {
        const LayerRect button = pauseButtonRect();
        drawButton(renderer, button);
        drawCentered(renderer, pauseLabel_, button.x + button.width / 2.0, button.y + button.height / 2.0);
    }
}

bool CombatHud::pauseButtonContains(float x, float y) const { return contains(pauseButtonRect(), x, y); }

bool CombatHud::saveButtonContains(float x, float y) const {
    return contains(saveButtonRect(saveLabel_.width()), x, y);
}

}  // namespace wf::ui
