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

}  // namespace wf::infra
