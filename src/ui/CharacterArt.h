#pragma once

#include "core/Roster.h"

namespace wf::ui {

// Cómo se muestra un luchador en la pantalla de selección. Vive en ui (no en core): es
// información de presentación ligada a los archivos de assets.
struct PortraitArt {
    const char* texturePath;  // relativa a la raíz de assets
    // Recorte de la pose estática, en píxeles de textura.
    int cropX;
    int cropY;
    int cropW;
    int cropH;
    // Escala de dibujo, multiplicada por la escala de pantalla/fondo (valores del legado).
    float scaleX;
    float scaleY;
};

[[nodiscard]] const PortraitArt& portraitArt(core::CharacterId id);

}  // namespace wf::ui
