#pragma once

#include "core/PlayerSlots.h"

#include <SDL3/SDL.h>

#include <memory>
#include <optional>
#include <unordered_map>

namespace wf::infra {

struct GamepadDeleter {
    void operator()(SDL_Gamepad* pad) const noexcept { SDL_CloseGamepad(pad); }
};

// Opens gamepads as they appear so their button events reach the scenes, and closes them on
// removal. Also owns the pad-to-player assignment (core::PlayerSlots), which stays stable
// while pads come and go. Requires SDL_INIT_GAMEPAD (SdlContext) and must be destroyed before it.
class GamepadManager {
public:
    void handleEvent(const SDL_Event& event);

    // The player this pad controls, or nullopt for pads without a slot (or unknown ids).
    [[nodiscard]] std::optional<core::Player> playerFor(SDL_JoystickID id) const;

private:
    std::unordered_map<SDL_JoystickID, std::unique_ptr<SDL_Gamepad, GamepadDeleter>> pads_;
    core::PlayerSlots slots_;
};

}  // namespace wf::infra
