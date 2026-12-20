#include "ui/CombatScene.h"

#include "core/combat/CombatConstants.h"
#include "infra/SdlContext.h"
#include "ui/MenuScene.h"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <random>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

constexpr double kScreenW = SdlContext::kLogicalWidth;

// Cada fuente de azar (combate y presentación de cada luchador) recibe su propia semilla.
uint32_t freshSeed() {
    static random_device device;
    return device();
}

// Cámara PROVISIONAL (hasta el slice del escenario): fija en el punto medio entre los luchadores,
// sin salirse del escenario. Como los luchadores no pueden separarse más de 0.97 * ancho de pantalla,
// siempre caben ambos.
double provisionalCameraX(const Fighter& a, const Fighter& b) {
    const double middle = (a.x() + b.x()) * 0.5;
    return clamp(middle - kScreenW * 0.5, 0.0, kStageWidth - kScreenW);
}

HeldActions keyboardActions(Player player) {
    const bool* keys = SDL_GetKeyboardState(nullptr);
    HeldActions held;
    if (player == Player::One) {
        held.left = keys[SDL_SCANCODE_A];
        held.right = keys[SDL_SCANCODE_D];
        held.jump = keys[SDL_SCANCODE_W];
        held.crouch = keys[SDL_SCANCODE_S];
        held.punch = keys[SDL_SCANCODE_SPACE];
        held.kick = keys[SDL_SCANCODE_F];
    } else {
        held.left = keys[SDL_SCANCODE_LEFT];
        held.right = keys[SDL_SCANCODE_RIGHT];
        held.jump = keys[SDL_SCANCODE_UP];
        held.crouch = keys[SDL_SCANCODE_DOWN];
        held.punch = keys[SDL_SCANCODE_I];
        held.kick = keys[SDL_SCANCODE_K];
    }
    return held;
}

SDL_FRect toScreen(const Rect& r, double cameraX) {
    return {static_cast<float>(r.left - cameraX), static_cast<float>(r.top), static_cast<float>(r.width),
            static_cast<float>(r.height)};
}

}  // namespace

CombatScene::CombatScene(SceneContext context, Matchup matchup)
    : context_(context),
      match_(matchup, makeSeededRandom(freshSeed())),
      sprite1_(context.textures, matchup.player1, makeSeededRandom(freshSeed())),
      sprite2_(context.textures, matchup.player2, makeSeededRandom(freshSeed())) {
    // Se ceban los trackers con lo que ya está apretado (p. ej. el Espacio o la A con que se
    // confirmó en el selector), para que no cuente como pulsación en el primer tick.
    (void)tracker1_.next(heldActions(Player::One));
    (void)tracker2_.next(heldActions(Player::Two));
}

HeldActions CombatScene::heldActions(Player player) const {
    const HeldActions keyboard = keyboardActions(player);
    const HeldActions pad = context_.gamepads.heldActions(player);
    return {keyboard.left || pad.left,   keyboard.right || pad.right, keyboard.jump || pad.jump,
            keyboard.crouch || pad.crouch, keyboard.punch || pad.punch, keyboard.kick || pad.kick};
}

void CombatScene::goBack() {
    context_.scenes.requestChange(make_unique<MenuScene>(context_));
}

void CombatScene::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        switch (event.key.key) {
            case SDLK_ESCAPE: goBack(); break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER: confirm_ = true; break;
            case SDLK_F1: showBoxes_ = !showBoxes_; break;
            default: break;
        }
    } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
               context_.gamepads.playerFor(event.gbutton.which)) {
        if (event.gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
            goBack();
        } else if (event.gbutton.button == SDL_GAMEPAD_BUTTON_START) {
            confirm_ = true;
        }
    }
}

void CombatScene::update(double dt) {
    const FighterInput input1 = tracker1_.next(heldActions(Player::One));
    const FighterInput input2 = tracker2_.next(heldActions(Player::Two));
    const bool confirm = confirm_;
    confirm_ = false;

    // Provisional: al terminar el combate, confirmar vuelve al menú (el ranking llega en otro slice).
    if (confirm && match_.phase() == MatchPhase::MatchOver) {
        goBack();
        return;
    }
    match_.update(dt, input1, input2, confirm);

    const auto& result = match_.result();
    const bool decidedByKnockOut = result && result->decidedByKnockOut;
    const Fighter& p1 = match_.round().fighter(Player::One);
    const Fighter& p2 = match_.round().fighter(Player::Two);
    sprite1_.update(dt, p1, p2, decidedByKnockOut);
    sprite2_.update(dt, p2, p1, decidedByKnockOut);
}

void CombatScene::drawBoxes(SDL_Renderer& renderer, double cameraX) const {
    for (const Player player : {Player::One, Player::Two}) {
        const Fighter& fighter = match_.round().fighter(player);
        SDL_SetRenderDrawColor(&renderer, 0, 200, 255, 255);
        const SDL_FRect hurt = toScreen(fighter.hurtbox(), cameraX);
        SDL_RenderRect(&renderer, &hurt);
        if (const auto hit = fighter.hitbox()) {
            SDL_SetRenderDrawColor(&renderer, 255, 40, 40, 255);
            const SDL_FRect box = toScreen(*hit, cameraX);
            SDL_RenderRect(&renderer, &box);
        }
    }
}

void CombatScene::render(SDL_Renderer& renderer) {
    const Fighter& p1 = match_.round().fighter(Player::One);
    const Fighter& p2 = match_.round().fighter(Player::Two);
    const double cameraX = provisionalCameraX(p1, p2);

    // Fondo liso (el escenario real es el slice 3). Una línea tenue marca el suelo.
    SDL_SetRenderDrawColor(&renderer, 40, 40, 48, 255);
    SDL_RenderLine(&renderer, 0.0F, static_cast<float>(kGroundY), static_cast<float>(kScreenW),
                   static_cast<float>(kGroundY));

    // P1 primero y P2 encima.
    sprite1_.draw(renderer, p1, cameraX);
    sprite2_.draw(renderer, p2, cameraX);

    if (showBoxes_) {
        drawBoxes(renderer, cameraX);
    }
}

}  // namespace wf::ui
