#pragma once

#include <SDL3/SDL.h>

#include <memory>
#include <unordered_map>

namespace wf::infra {

struct GamepadDeleter {
    void operator()(SDL_Gamepad* pad) const noexcept { SDL_CloseGamepad(pad); }
};

// Opens gamepads as they appear so their button events reach the scenes, and closes them on
// removal. Requires SDL_INIT_GAMEPAD (SdlContext) and must be destroyed before it.
class GamepadManager {
public:
    void handleEvent(const SDL_Event& event);

private:
    std::unordered_map<SDL_JoystickID, std::unique_ptr<SDL_Gamepad, GamepadDeleter>> pads_;
};

}  // namespace wf::infra
