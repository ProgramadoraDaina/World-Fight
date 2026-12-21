#include "ui/CombatScene.h"

#include "ui/FighterAnimations.h"
#include "ui/LeaderboardScene.h"
#include "ui/MenuScene.h"

#include <cstdint>
#include <memory>
#include <random>

using namespace std;
using namespace wf::core;
using namespace wf::infra;

namespace wf::ui {

namespace {

// Cada fuente de azar (combate y presentación de cada luchador) recibe su propia semilla.
uint32_t freshSeed() {
    static random_device device;
    return device();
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

CombatScene::CombatScene(SceneContext context, Matchup matchup, optional<StageId> forcedStage)
    : context_(context),
      stage_(context.textures, forcedStage.value_or(pickStage(makeSeededRandom(freshSeed())))),
      match_(matchup, makeSeededRandom(freshSeed())),
      sprite1_(context.textures, matchup.player1, makeSeededRandom(freshSeed())),
      sprite2_(context.textures, matchup.player2, makeSeededRandom(freshSeed())),
      hud_(context.textures, context.fonts) {
    primeInputs();
}

void CombatScene::primeInputs() {
    // Se ceban los trackers con lo que ya está apretado (p. ej. el Espacio o la A con que se
    // confirmó en el selector, o una tecla mantenida durante la pausa), para que no cuente como
    // pulsación en el primer tick.
    (void)tracker1_.next(heldActions(Player::One));
    (void)tracker2_.next(heldActions(Player::Two));
}

void CombatScene::togglePause() {
    paused_ = !paused_;
    // Al pausar o reanudar se descarta cualquier confirmación pendiente y, al volver a jugar, se
    // recuerda lo que está apretado para que no se filtre como flanco en el primer tick.
    confirm_ = false;
    if (!paused_) {
        primeInputs();
    }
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

// Fin del combate (Enter / START / botón de guardar): con ganador se abre el ranking en modo guardado;
// con BothLose (desempate también empatado) no hay nada que guardar y se vuelve al menú.
void CombatScene::finishMatch() {
    const auto& result = match_.result();
    if (result && result->outcome == MatchOutcome::Winner && result->winner) {
        context_.scenes.requestChange(
            make_unique<LeaderboardScene>(context_, LeaderboardSaveRequest{*result->winner, result->winnerScore}));
    } else {
        goBack();
    }
}

// Enter / START: en la pausa vuelven al menú; fuera de ella confirman los carteles.
void CombatScene::handleEvent(const SDL_Event& event) {
    const auto confirmPressed = [this] {
        if (paused_) {
            goBack();
        } else {
            confirm_ = true;
        }
    };

    if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat) {
        switch (event.key.key) {
            case SDLK_ESCAPE: togglePause(); break;
            case SDLK_RETURN:
            case SDLK_KP_ENTER: confirmPressed(); break;
            case SDLK_F1: showBoxes_ = !showBoxes_; break;
            default: break;
        }
    } else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN &&
               context_.gamepads.playerFor(event.gbutton.which)) {
        if (event.gbutton.button == SDL_GAMEPAD_BUTTON_BACK) {
            togglePause();
        } else if (event.gbutton.button == SDL_GAMEPAD_BUTTON_START) {
            confirmPressed();
        }
    } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN && event.button.button == SDL_BUTTON_LEFT) {
        const float x = event.button.x;
        const float y = event.button.y;
        if (paused_) {
            if (hud_.pauseButtonContains(x, y)) goBack();
        } else if (currentMessage().offersSaveScore && hud_.saveButtonContains(x, y)) {
            confirm_ = true;  // mismo efecto que Enter en el cartel de fin de combate
        }
    }
}

HudMessage CombatScene::currentMessage() const {
    const auto& result = match_.result();
    const bool decidedByKnockOut = result && result->decidedByKnockOut;
    const Fighter& p1 = match_.round().fighter(Player::One);
    const Fighter& p2 = match_.round().fighter(Player::Two);
    HudMessageInput input;
    input.phase = match_.phase();
    input.lastRound = match_.lastRoundResult();
    input.result = result;
    input.roundNumber = match_.roundNumber();
    input.knockoutsFinished = knockoutFinished(p1, decidedByKnockOut) && knockoutFinished(p2, decidedByKnockOut);
    return hudMessage(input);
}

void CombatScene::update(double dt) {
    // Pausa: el combate no avanza (decisión 14 de COMBAT_RULES.md) ni se animan los luchadores.
    if (paused_) {
        return;
    }

    const FighterInput input1 = tracker1_.next(heldActions(Player::One));
    const FighterInput input2 = tracker2_.next(heldActions(Player::Two));
    // Como en el legado, confirmar solo cuenta con un cartel a la vista: así un Enter durante la
    // caída o la muerte del perdedor no se saltea la animación ni el cartel de la ronda.
    const bool confirm = confirm_ && currentMessage().kind != HudMessageKind::None;
    confirm_ = false;

    if (confirm && match_.phase() == MatchPhase::MatchOver) {
        finishMatch();
        return;
    }
    match_.update(dt, input1, input2, confirm);
    // Las rachas se actualizan una sola vez, apenas se conoce el resultado final del combate.
    if (match_.phase() == MatchPhase::MatchOver && !streaksRecorded_ && match_.result()) {
        context_.streaks.record(*match_.result());
        streaksRecorded_ = true;
    }
    if (match_.phase() == MatchPhase::Fighting) {
        tieBreakRound_ = match_.isTieBreakRound();
    }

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
    const double cameraX = stage_.cameraLeft(p1, p2);

    // Orden del legado (Combate::Draw): capas traseras, "Fight!", luchadores (P1 primero y P2 encima),
    // indicadores, capas delanteras y, al final, el HUD.
    stage_.drawBack(renderer, cameraX);
    hud_.drawFightLabel(renderer, tieBreakRound_);

    sprite1_.draw(renderer, p1, cameraX);
    sprite2_.draw(renderer, p2, cameraX);

    stage_.drawIndicators(renderer, p1, p2, cameraX);
    stage_.drawFront(renderer, cameraX);

    HudState hud;
    hud.life1 = p1.life();
    hud.life2 = p2.life();
    hud.clockSeconds = match_.round().displaySeconds();
    hud.score1 = match_.score(Player::One);
    hud.score2 = match_.score(Player::Two);
    hud.message = currentMessage();
    hud.paused = paused_;
    hud_.draw(renderer, hud);

    // Ayuda de desarrollo: las cajas se dibujan al final para verse sobre las capas delanteras.
    if (showBoxes_) {
        drawBoxes(renderer, cameraX);
    }
}

}  // namespace wf::ui
