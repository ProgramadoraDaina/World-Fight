#pragma once

#include "core/CharacterSelection.h"
#include "core/Roster.h"
#include "infra/TextLabel.h"
#include "ui/Scene.h"
#include "ui/SceneContext.h"

#include <vector>

namespace wf::ui {

// Selección de personaje. Esta escena solo traduce la entrada en llamadas a
// core::CharacterSelection y la dibuja.
//   P1: WASD, clic izquierdo o gamepad 1   P2: flechas, clic derecho o gamepad 2
//   Enter/Espacio/"Jugar"/gamepad A inician el combate cuando ambos eligieron;
//   ESC/"Volver"/gamepad B vuelven.
class SelectorScene final : public Scene {
public:
    explicit SelectorScene(SceneContext context);

    void handleEvent(const SDL_Event& event) override;
    void update(double dt) override;
    void render(SDL_Renderer& renderer) override;

private:
    struct Portrait {
        core::CharacterId id;
        SDL_Texture* texture;
        SDL_FRect source;
        SDL_FRect rect;
    };
    struct Button {
        infra::TextLabel label;
        SDL_FRect rect;
        float labelX;
        float labelY;
    };

    void handleKey(SDL_Keycode key);
    void handleMouse(const SDL_MouseButtonEvent& button);
    void handleGamepad(const SDL_GamepadButtonEvent& button);
    void startFight();
    void goBack();
    void refreshStatus();
    void drawPortrait(SDL_Renderer& renderer, const Portrait& portrait) const;

    SceneContext context_;
    SDL_Texture* background_;
    SDL_Texture* logo_;
    SDL_FRect logoRect_{};
    float uiScale_;
    std::vector<Portrait> portraits_;
    Button play_;
    Button back_;
    infra::TextLabel status1_;
    infra::TextLabel status2_;
    SDL_FPoint status1Pos_{};
    SDL_FPoint status2Pos_{};
    core::CharacterSelection selection_;
};

}  // namespace wf::ui
