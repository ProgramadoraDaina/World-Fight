#pragma once

#include "core/Roster.h"

namespace wf::ui {

// How a fighter is shown on the selection screen. Lives in ui (not core): it is
// presentation data tied to the asset files.
struct PortraitArt {
    const char* texturePath;  // relative to the asset root
    // Crop of the static pose, in texture pixels.
    int cropX;
    int cropY;
    int cropW;
    int cropH;
    // Draw scale, multiplied by the screen/background scale (legacy values).
    float scaleX;
    float scaleY;
};

[[nodiscard]] const PortraitArt& portraitArt(core::CharacterId id);

}  // namespace wf::ui
