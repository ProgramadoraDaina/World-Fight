#pragma once

#include "infra/FontCache.h"
#include "infra/TextureCache.h"
#include "ui/SceneControl.h"

namespace wf::ui {

// Shared services a scene needs to load resources and to create/request the next scene.
// Holds references only; the owner (app::Game) outlives every scene.
struct SceneContext {
    infra::TextureCache& textures;
    infra::FontCache& fonts;
    SceneControl& scenes;
};

}  // namespace wf::ui
