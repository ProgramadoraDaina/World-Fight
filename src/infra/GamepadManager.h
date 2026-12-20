#pragma once

#include "core/PlayerSlots.h"
#include "core/combat/FighterInput.h"

#include <SDL3/SDL.h>

#include <memory>
#include <optional>
#include <unordered_map>

namespace wf::infra {

struct GamepadDeleter {
    void operator()(SDL_Gamepad* pad) const noexcept { SDL_CloseGamepad(pad); }
};

// Abre los gamepads a medida que aparecen para que sus eventos de botón lleguen a las escenas, y
// los cierra al quitarse. También gestiona la asignación pad-jugador (core::PlayerSlots), que se
// mantiene estable mientras los pads van y vienen. Requiere SDL_INIT_GAMEPAD (SdlContext) y
// debe destruirse antes que él.
class GamepadManager {
public:
    void handleEvent(const SDL_Event& event);

    // El jugador que controla este pad, o nullopt para pads sin slot (o ids desconocidos).
    [[nodiscard]] std::optional<core::Player> playerFor(SDL_JoystickID id) const;

    // Acciones de combate mantenidas ahora mismo en el pad de este jugador (todas en falso si no
    // tiene pad). Cruceta o stick izquierdo mueven, salta y agachan; A = puño, X = patada.
    [[nodiscard]] core::HeldActions heldActions(core::Player player) const;

private:
    std::unordered_map<SDL_JoystickID, std::unique_ptr<SDL_Gamepad, GamepadDeleter>> pads_;
    core::PlayerSlots slots_;
};

}  // namespace wf::infra
