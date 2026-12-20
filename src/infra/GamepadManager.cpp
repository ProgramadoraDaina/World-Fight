#include "infra/GamepadManager.h"

using namespace std;
using namespace wf::core;

namespace wf::infra {

void GamepadManager::handleEvent(const SDL_Event& event) {
    if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
        const SDL_JoystickID id = event.gdevice.which;
        if (pads_.contains(id)) {
            return;
        }
        if (SDL_Gamepad* pad = SDL_OpenGamepad(id)) {
            pads_.emplace(id, unique_ptr<SDL_Gamepad, GamepadDeleter>(pad));
            slots_.connect(id);
        } else {
            SDL_Log("Could not open gamepad %u: %s", static_cast<unsigned>(id), SDL_GetError());
        }
    } else if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
        pads_.erase(event.gdevice.which);
        slots_.disconnect(event.gdevice.which);
    }
}

optional<Player> GamepadManager::playerFor(SDL_JoystickID id) const {
    return slots_.playerFor(id);
}

HeldActions GamepadManager::heldActions(Player player) const {
    // Zona muerta del stick, sobre un rango de -32768..32767.
    constexpr Sint16 kStickThreshold = 16000;
    HeldActions held;
    for (const auto& [id, pad] : pads_) {
        if (slots_.playerFor(id) != player) {
            continue;
        }
        const Sint16 stickX = SDL_GetGamepadAxis(pad.get(), SDL_GAMEPAD_AXIS_LEFTX);
        const Sint16 stickY = SDL_GetGamepadAxis(pad.get(), SDL_GAMEPAD_AXIS_LEFTY);
        held.left = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_DPAD_LEFT) || stickX < -kStickThreshold;
        held.right = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_DPAD_RIGHT) || stickX > kStickThreshold;
        held.jump = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_DPAD_UP) || stickY < -kStickThreshold;
        held.crouch = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_DPAD_DOWN) || stickY > kStickThreshold;
        held.punch = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_SOUTH);
        held.kick = SDL_GetGamepadButton(pad.get(), SDL_GAMEPAD_BUTTON_WEST);
        break;
    }
    return held;
}

}  // namespace wf::infra
