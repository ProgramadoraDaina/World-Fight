#pragma once

#include "infra/FontCache.h"
#include "infra/GamepadManager.h"
#include "infra/TextureCache.h"
#include "ui/SceneControl.h"

namespace wf::ui {

// Servicios compartidos que una escena necesita para cargar recursos y crear/solicitar la
// siguiente escena. Solo guarda referencias; el dueño (app::Game) sobrevive a todas las escenas.
struct SceneContext {
    infra::TextureCache& textures;
    infra::FontCache& fonts;
    const infra::GamepadManager& gamepads;
    SceneControl& scenes;
};

}  // namespace wf::ui
