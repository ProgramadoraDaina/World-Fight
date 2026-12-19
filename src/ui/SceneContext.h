#pragma once

#include "infra/FontCache.h"
#include "infra/GamepadManager.h"
#include "infra/TextureCache.h"
#include "ui/SceneControl.h"

namespace wf::ui {

// Shared services a scene needs to load resources and to create/request the next scene.
// Holds references only; the owner (app::Game) outlives every scene.
struct SceneContext {
    infra::TextureCache& textures;
    infra::FontCache& fonts;
    const infra::GamepadManager& gamepads;
    SceneControl& scenes;
};

}  // namespace wf::ui
