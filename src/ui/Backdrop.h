#pragma once

#include <SDL3/SDL.h>

namespace wf::ui {

// Draws the texture scaled to cover the whole logical screen (aspect kept, overflow cropped).
void drawCoverBackdrop(SDL_Renderer& renderer, SDL_Texture& texture);

}  // namespace wf::ui
