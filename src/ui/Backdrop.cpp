#include "ui/Backdrop.h"

#include "infra/SdlContext.h"

#include <algorithm>

using namespace std;
using namespace wf::infra;

namespace wf::ui {

void drawCoverBackdrop(SDL_Renderer& renderer, SDL_Texture& texture) {
    float w = 0.0F;
    float h = 0.0F;
    SDL_GetTextureSize(&texture, &w, &h);
    const auto screenW = static_cast<float>(SdlContext::kLogicalWidth);
    const auto screenH = static_cast<float>(SdlContext::kLogicalHeight);
    const float scale = max(screenW / w, screenH / h);
    // Recorta el origen (anclado arriba a la izquierda, como el sprite legado) en vez de dibujar
    // fuera de la pantalla.
    const SDL_FRect src{0.0F, 0.0F, min(w, screenW / scale), min(h, screenH / scale)};
    const SDL_FRect dst{0.0F, 0.0F, src.w * scale, src.h * scale};
    SDL_RenderTexture(&renderer, &texture, &src, &dst);
}

}  // namespace wf::ui
