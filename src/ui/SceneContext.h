#pragma once

#include "infra/FontCache.h"
#include "core/WinStreaks.h"
#include "infra/GamepadManager.h"
#include "infra/LeaderboardStore.h"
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
    // Ranking en disco y rachas de la sesión: viven en app::Game, no en una escena.
    infra::LeaderboardStore& leaderboards;
    core::WinStreaks& streaks;
};

}  // namespace wf::ui
